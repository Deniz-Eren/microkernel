##
# @file     test_runner.py
# @brief    Headless QEMU serial-output assertion harness for boot images
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

# need:: VER_BOOT_0001 VER_BOOT_0002 VER_BOOT_0003 VER_BOOT_0004
# need:: VER_BOOT_0005 VER_BOOT_0006 VER_BOOT_0008 VER_BOOT_0009 VER_BOOT_0010
# need:: VER_BOOT_0011 VER_BOOT_0012 VER_BOOT_0014
# need:: VER_MEM_0001 VER_MEM_0002 VER_MEM_0003 VER_MEM_0004 VER_MEM_0005
# need:: VER_PROC_0001 VER_PROC_0002 VER_PROC_0003 VER_PROC_0004
# need:: VER_PROC_0005 VER_PROC_0006 VER_PROC_0007 VER_PROC_0012
# need:: VER_IPC_0001 VER_IPC_0002
# need:: VER_IPC_0003 VER_IPC_0004 VER_IPC_0005 VER_IPC_0006 VER_IPC_0007
# need:: VER_IPC_0008 VER_IPC_0009 VER_IPC_0011 VER_IPC_0012 VER_IPC_0013
# need:: VER_IPC_0017 VER_IPC_0018 VER_IPC_0019
# need:: VER_SIG_0001 VER_SIG_0002 VER_PROC_0011 VER_LIBC_0001 VER_LIBC_0003
# need:: VER_LIBC_0004 VER_LIBC_0032
# need:: VER_LIBC_0005 VER_LIBC_0006 VER_LIBC_0007 VER_LIBC_0008 VER_LIBC_0009
# need:: VER_LIBC_0010 VER_LIBC_0011 VER_LIBC_0012 VER_LIBC_0013 VER_LIBC_0014
# need:: VER_LIBC_0015 VER_LIBC_0016 VER_LIBC_0017 VER_LIBC_0018 VER_LIBC_0019
# need:: VER_LIBC_0020 VER_LIBC_0021 VER_LIBC_0022 VER_LIBC_0023 VER_LIBC_0024
# need:: VER_LIBC_0025 VER_LIBC_0026 VER_LIBC_0027 VER_LIBC_0028 VER_LIBC_0029
# need:: VER_LIBC_0030 VER_LIBC_0031 VER_LIBC_0032 VER_LIBC_0033 VER_LIBC_0034
# need:: VER_LIBC_0035
# need:: VER_LIBC_0036 VER_LIBC_0037 VER_LIBC_0038 VER_LIBC_0039
# need:: VER_LIBC_0040 VER_LIBC_0041 VER_LIBC_0042 VER_LIBC_0043
# need:: VER_LIBC_0075 VER_LIBC_0076
# need:: VER_DOCS_0005 VER_DOCS_0006
"""Headless QEMU serial-output assertion harness for Microkernel.

Boots build/x86-64/microkernel-test.iso (or build/arm64/kernel-test.elf with
--arch arm64), pipes the serial console to stdout, and asserts that an unordered
set of regex patterns appears on the serial line. Exits 0 on success.

Usage:
    test_runner.py [--arch x86-64|arm64]
                   [--iso build/x86-64/microkernel-test.iso] [--kernel
                   build/arm64/kernel-test.elf] [--timeout 120] --expect 'regex'
                   [--expect-file path] [--cov-out dir --wait-cov]
                   [--extra-qemu-arg '...']
"""
from __future__ import annotations

import argparse
from pathlib import Path
import re
import shlex
import shutil
import signal
import struct
import subprocess
import sys
import tempfile
import threading
import time
from typing import Iterable, Sequence

_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(_ROOT / "tools" / "coverage"))
from generate_report import CoverageStreamDecoder  # noqa: E402

_FATAL_PATTERNS = (
    re.compile(r"!!! kernel exception"),
    re.compile(r"!!! system halted"),
    re.compile(r"\bPANIC:"),
)
_SPAWN_RE = re.compile(r"spawned '([^']+)' pid=(\d+)")
_ZOMBIE_RE = re.compile(r"pid (\d+) became zombie \(exit (-?\d+)\)")
_RIP_RE = re.compile(r"\b(?:rip|ELR)=(?:0x)?([0-9a-fA-F]+)\b")
_CR2_RE = re.compile(r"(?:cr2\(fault addr\)|\bFAR)=(?:0x)?([0-9a-fA-F]+)")
_FAIL_LINE_RE = re.compile(r"\[FAIL\]")
_TAG_RE = re.compile(r"^@(\S+)(?:\s+|$)")
_VALID_TAGS = frozenset({"x86-64", "arm64"})
_CORE_SERVERS = frozenset(
    {
        "sysproc",
        "ttyserv",
        "pipeserv",
        "sockserv",
        "vfsserv",
        "ipcserv",
        "rtcdrv",
        "blkdrv",
        "netserv",
        "sh",
    }
)


ARCH_QEMU_PROFILES = {
    "x86-64": {
        "qemu": "qemu-system-x86_64",
        "cpu": "max",
        "flags": [
            "-machine", "q35,accel=kvm:tcg",
            "-m", "256M",
        ],
    },
    "arm64": {
        "qemu": "qemu-system-aarch64",
        "cpu": None,
        "flags": [
            "-M", "raspi4b",
        ],
    },
}


def build_arg_parser() -> argparse.ArgumentParser:
    ap = argparse.ArgumentParser()
    ap.add_argument("--arch", choices=("x86-64", "arm64"), default="x86-64")
    ap.add_argument("--iso", default="build/x86-64/microkernel-test.iso")
    ap.add_argument("--kernel", default="build/arm64/kernel-test.elf")
    ap.add_argument("--boot-tar", default=None)
    ap.add_argument("--timeout", type=float, default=300.0)
    ap.add_argument("--expect", action="append", default=[])
    ap.add_argument("--expect-file", action="append", default=[])
    ap.add_argument("--cov-out", default=None)
    ap.add_argument("--wait-cov", action="store_true")
    ap.add_argument("--extra-qemu-arg", action="append", default=[])
    ap.add_argument(
        "--qemu-arg",
        action="append",
        default=[],
        dest="qemu_arg",
        help="Alias for --extra-qemu-arg (repeatable).",
    )
    ap.add_argument(
        "--no-fail-fast",
        action="store_true",
        help="Do not abort early on kernel exception, halt, or PANIC lines.",
    )
    ap.add_argument(
        "--fail-on-fail",
        action=argparse.BooleanOptionalAction,
        default=True,
        help="Abort on an unexpected Ring 3 [FAIL] line (default: enabled).",
    )
    ap.add_argument(
        "--blk-img",
        default=None,
        help="Block image path. Default: fresh temporary test-blk.img."
        " 'none' boots without a disk.",
    )
    ap.add_argument(
        "-v",
        "--verbose",
        action="store_true",
        help="Accepted for compatibility; serial output always streams.",
    )
    ap.add_argument(
        "--dump",
        type=float,
        default=0.0,
        metavar="SEC",
        help="Boot for SEC seconds (or until fatal fault) and dump serial log.",
    )
    ap.add_argument("--cpu", default=None)
    ap.add_argument("--smp", type=int, default=2)
    ap.add_argument("--qemu", default=None)
    ap.add_argument("--objcopy", default="llvm-objcopy")
    ap.add_argument(
        "--bootargs",
        default="",
        help="Kernel bootargs string for the /chosen bootargs property.",
    )
    ap.add_argument(
        "--write-dtb",
        type=Path,
        default=None,
        metavar="PATH",
        help="Write the arm64 test DTB to PATH and exit without booting QEMU.",
    )
    return ap


def parse_expect_line(
    line: str, arch: str, source: str, lineno: int
) -> str | None:
    stripped = line.strip()
    if not stripped or stripped.startswith("#"):
        return None
    rest = stripped
    tags: list[str] = []
    while rest.startswith("@"):
        match = _TAG_RE.match(rest)
        if match is None:
            raise ValueError(f"{source}:{lineno}: invalid tag")
        tags.append(match.group(1))
        rest = rest[match.end():]
    if len(tags) > 1:
        raise ValueError(
            f"{source}:{lineno}: only one architecture tag is allowed"
        )
    if tags:
        tag = tags[0]
        if tag not in _VALID_TAGS:
            raise ValueError(f"{source}:{lineno}: unknown tag '@{tag}'")
        if tag != arch:
            return None
    regex = rest.strip()
    if not regex:
        raise ValueError(f"{source}:{lineno}: empty expectation regex")
    return regex


def parse_expect_lines(
    lines: Iterable[str], arch: str, source: str
) -> list[str]:
    result: list[str] = []
    for lineno, line in enumerate(lines, 1):
        pattern = parse_expect_line(line, arch, source, lineno)
        if pattern is not None:
            result.append(pattern)
    return result


def load_expect_file(path: str, arch: str) -> list[str]:
    p = Path(path)
    if not p.is_file():
        print(
            f"[test_runner] error: expect file not found: {path}\n"
            "  Note: inside the container, use a path inside the repository "
            "(mounted at /workspace), not host /tmp.",
            file=sys.stderr,
        )
        raise SystemExit(2)
    try:
        with p.open("r", encoding="utf-8") as fh:
            return parse_expect_lines(fh, arch, str(p))
    except (OSError, ValueError) as exc:
        print(f"[test_runner] error: {exc}", file=sys.stderr)
        raise SystemExit(2)


def prepare_block_image(
    blk_img: str | None, work_dir: Path
) -> Path | None:
    if blk_img == "none":
        return None
    if blk_img is None:
        blk_path = work_dir / "test-blk.img"
    else:
        blk_path = Path(blk_img)
        if blk_path.exists():
            return blk_path
        blk_path.parent.mkdir(parents=True, exist_ok=True)
    if not blk_path.exists():
        blk_path.parent.mkdir(parents=True, exist_ok=True)
        blk_path.write_bytes(b"\x00" * (2 * 1024 * 1024))
    return blk_path


def build_test_dtb(out: Path, bootargs: str = "") -> None:
    """Build a minimal flat device tree blob for the raspi4b boot test.

    The blob carries a 2 GiB ``/memory@0`` node (QEMU patches it to the machine
    RAM), one ``/memreserve/`` entry, and one ``/reserved-memory`` child, plus
    an optional ``/chosen`` ``bootargs`` string for interactive runs. The
    ``/memreserve/`` list ends with the ``{0, 0}`` terminator entry of the DT
    specification.
    """

    def pad4(data: bytes) -> bytes:
        return data + b"\0" * (-len(data) % 4)

    strings = b""

    def string_offset(name: bytes) -> int:
        nonlocal strings
        off = strings.find(name)
        if off < 0:
            off = len(strings)
            strings += name + b"\0"
        return off

    fdt_begin_node, fdt_end_node, fdt_prop, fdt_end = 1, 2, 3, 9
    mem_rsv = [(0x3B400000, 0x100000), (0, 0)]
    struct_block = b""

    def prop(name: bytes, value: bytes) -> None:
        nonlocal struct_block
        struct_block += struct.pack(
            ">III", fdt_prop, len(value), string_offset(name)
        )
        struct_block += pad4(value)

    def begin_node(name: str) -> None:
        nonlocal struct_block
        struct_block += struct.pack(">I", fdt_begin_node)
        struct_block += pad4(name.encode() + b"\0")

    def end_node() -> None:
        nonlocal struct_block
        struct_block += struct.pack(">I", fdt_end_node)

    begin_node("")
    prop(b"#address-cells", struct.pack(">I", 2))
    prop(b"#size-cells", struct.pack(">I", 1))
    prop(b"compatible", b"raspberrypi,4-model-b\0brcm,bcm2711\0")
    if bootargs:
        begin_node("chosen")
        prop(b"bootargs", bootargs.encode() + b"\0")
        end_node()
    begin_node("cpus")
    prop(b"#address-cells", struct.pack(">I", 1))
    prop(b"#size-cells", struct.pack(">I", 0))
    for hw in range(4):
        begin_node(f"cpu@{hw}")
        prop(b"device_type", b"cpu\0")
        prop(b"reg", struct.pack(">I", hw))
        prop(b"enable-method", b"spin-table\0")
        prop(b"cpu-release-addr", struct.pack(">II", 0, 0xD8 + 8 * hw))
        prop(b"status", b"okay\0")
        end_node()
    end_node()
    begin_node("memory@0")
    prop(b"device_type", b"memory\0")
    prop(b"reg", struct.pack(">III", 0, 0, 0x80000000))
    end_node()
    begin_node("reserved-memory")
    prop(b"compatible", b"simple-bus\0")
    begin_node("cma@3a000000")
    prop(b"compatible", b"shared-dma-pool\0")
    prop(b"reg", struct.pack(">III", 0, 0x3A000000, 0x02000000))
    prop(b"no-map", b"")
    end_node()
    end_node()
    struct_block += struct.pack(">I", fdt_end)
    struct_block = pad4(struct_block)

    header_size = 40
    off_mem_rsvmap = header_size
    off_struct = off_mem_rsvmap + 16 * len(mem_rsv)
    off_strings = off_struct + len(struct_block)
    totalsize = off_strings + len(strings)
    header = struct.pack(
        ">10I",
        0xD00DFEED,
        totalsize,
        off_struct,
        off_strings,
        off_mem_rsvmap,
        17,
        16,
        0,
        len(strings),
        len(struct_block),
    )
    blob = header + b"".join(
        struct.pack(">QQ", base, size) for base, size in mem_rsv
    )
    blob += struct_block + strings
    out.write_bytes(blob)


def build_cmd(args, work_dir: Path) -> list[str]:
    profile = ARCH_QEMU_PROFILES.get(args.arch)
    if profile is None:
        raise SystemExit(f"test_runner: unsupported --arch '{args.arch}'")
    qemu_bin = args.qemu or profile["qemu"]
    cpu_model = args.cpu or profile["cpu"]
    cmd = shlex.split(qemu_bin) + list(profile["flags"])
    if args.arch == "x86-64":
        cmd.extend(["-smp", str(args.smp)])
        if cpu_model:
            cmd.extend(["-cpu", cpu_model])
        cmd.extend([
            "-cdrom", args.iso,
            "-serial", "stdio",
            "-display", "none",
            "-no-reboot",
            "-no-shutdown",
            "-monitor", "none",
        ])
    else:
        if cpu_model:
            cmd.extend(["-cpu", cpu_model])
        kernel_path = Path(args.kernel)
        kernel_img = work_dir / f"{kernel_path.stem}.img"
        subprocess.run(
            [args.objcopy, "-O", "binary", str(kernel_path),
             str(kernel_img)],
            check=True,
            capture_output=True,
            text=True,
        )
        dtb = work_dir / "test-runner-arm64.dtb"
        build_test_dtb(dtb, bootargs=args.bootargs)
        boot_tar = Path(args.boot_tar)
        cmd.extend([
            "-kernel", str(kernel_img),
            "-dtb", str(dtb),
            "-initrd", str(boot_tar),
            "-serial", "stdio",
            "-display", "none",
            "-no-reboot",
        ])
        # The arm64 boot spawns netserv, so attach the SLIRP-backed usb-net CDC
        # device on the DWC2 root port (the port=1 claim avoids the virtual hub
        # that QEMU chains onto single-port USB buses).
        cmd.extend([
            "-netdev", "user,id=net0",
            "-device", "usb-net,port=1,netdev=net0",
        ])
    blk_path = prepare_block_image(args.blk_img, work_dir)
    if blk_path is not None:
        if args.arch == "x86-64":
            cmd.extend([
                "-drive", f"id=hd0,file={blk_path},if=none,format=raw",
                "-device", "virtio-blk-pci,drive=hd0,disable-legacy=on",
            ])
        else:
            # The raspi4b model wires -drive if=sd to the BCM2711 SD card slot
            # that the EMMC/EMMC2 SDHCI windows serve.
            cmd.extend(["-drive", f"file={blk_path},if=sd,format=raw"])
    if args.arch == "x86-64":
        cmd.extend([
            "-netdev", "user,id=net0",
            "-device", "virtio-net-pci,netdev=net0,disable-legacy=on",
        ])
    extras = list(args.extra_qemu_arg) + list(getattr(args, "qemu_arg", []))
    for extra in extras:
        cmd.extend(shlex.split(extra))
    return cmd


def is_expected_line(line: str, patterns: Sequence[re.Pattern[str]]) -> bool:
    return any(pattern.search(line) for pattern in patterns)


def _print_crash_diagnostics(
    arch: str,
    kernel_elf: Path,
    spawned: dict[int, str],
    zombies: dict[int, str],
    fail_lines: list[str],
    crash_rips: list[str],
    crash_cr2s: list[str],
) -> None:
    alive = [
        f"pid={pid} {spawned[pid]}"
        for pid in sorted(spawned)
        if pid not in zombies
    ]
    nonzero = [
        f"pid={pid} {spawned[pid]} exit={zombies[pid]}"
        for pid in sorted(spawned)
        if pid in zombies and zombies[pid] != "0"
    ]
    if nonzero:
        print("[test_runner] nonzero exits: " + ", ".join(nonzero[:20]))
    if alive:
        print("[test_runner] still alive: " + ", ".join(alive[:20]))
    if fail_lines:
        print("[test_runner] [FAIL] lines observed:")
        for fl in fail_lines[:20]:
            print("    " + fl.rstrip())
    if crash_rips:
        rip_hex = crash_rips[-1]
        rip_val = int(rip_hex, 16)
        pc_name = "ELR" if arch == "arm64" else "rip"
        fault_name = "FAR" if arch == "arm64" else "cr2"
        cr2_msg = f" {fault_name}=0x{crash_cr2s[-1]}" if crash_cr2s else ""
        print(f"[test_runner] crash address: {pc_name}=0x{rip_hex}{cr2_msg}")
        if rip_val >= 0xFFFF000000000000:
            addr2line = shutil.which("llvm-addr2line")
            if addr2line and kernel_elf.is_file():
                res = subprocess.run(
                    [
                        addr2line,
                        "-e",
                        str(kernel_elf),
                        "-f",
                        "-i",
                        f"0x{rip_hex}",
                    ],
                    capture_output=True,
                    text=True,
                )
                if res.returncode == 0 and res.stdout.strip():
                    print(f"[test_runner] llvm-addr2line ({kernel_elf.name}):")
                    for ln in res.stdout.strip().splitlines():
                        print("    " + ln)
        else:
            if rip_val >= 0x18000000:
                off = rip_val - 0x18000000
                print(
                    "[test_runner] Ring 3 interpreter fault hint: "
                    f"{pc_name}-0x18000000=0x{off:x} -> "
                    f"./scripts/env.sh llvm-addr2line -e "
                    f"build/{arch}/ld.so -f -i 0x{off:x}"
                )
            elif rip_val >= 0x400000:
                off = rip_val - 0x400000
                print(
                    "[test_runner] Ring 3 ET_DYN fault hint: "
                    f"{pc_name}-0x400000=0x{off:x} -> "
                    "./scripts/env.sh llvm-addr2line -e "
                    f"build/{arch}/<elf> -f -i 0x{off:x}"
                )


def main(argv: list[str] | None = None) -> int:
    ap = build_arg_parser()
    args = ap.parse_args(argv)

    if args.write_dtb is not None:
        if args.arch != "arm64":
            print(
                "[test_runner] error: --write-dtb requires --arch arm64",
                file=sys.stderr,
            )
            return 2
        out = Path(args.write_dtb)
        out.parent.mkdir(parents=True, exist_ok=True)
        build_test_dtb(out, bootargs=args.bootargs)
        print(f"[OK] boot.arm64 wrote DTB {out}")
        return 0

    if args.boot_tar is None:
        args.boot_tar = str(Path(args.kernel).with_name("boot.tar"))
    if args.arch == "arm64":
        kernel = Path(args.kernel)
        if not kernel.is_file():
            print(f"[FAIL] boot.arm64 missing kernel {kernel}")
            return 1
        boot_tar = Path(args.boot_tar)
        if not boot_tar.is_file():
            print(f"[FAIL] boot.arm64 missing boot.tar {boot_tar}")
            return 1

    dump_only = args.dump > 0.0
    fail_fast = not args.no_fail_fast
    fail_on_fail = args.fail_on_fail and fail_fast and not dump_only
    expects: list[str] = []
    if not dump_only:
        expects.extend(args.expect)
        for ef in args.expect_file:
            expects.extend(load_expect_file(ef, args.arch))
        if not args.expect and not args.expect_file:
            expects = load_expect_file(
                str(_ROOT / "scripts" / "qemu-expects.txt"), args.arch
            )

    if not dump_only and not expects:
        print("test_runner: no --expect patterns given", file=sys.stderr)
        return 2
    if dump_only:
        args.timeout = args.dump

    decoder = (
        CoverageStreamDecoder(Path(args.cov_out)) if args.cov_out else None
    )
    patterns = [re.compile(p) for p in expects]
    # Coverage runs stream millions of base64 profile lines. One combined
    # alternation pre-filter keeps the per-line Python cost to a single C-level
    # regex scan; individual patterns still decide which expectation matched.
    # Fall back to None when any pattern uses numeric backreferences or global
    # inline flags that cannot be safely wrapped inside an alternation.
    combined: re.Pattern[str] | None = None
    if patterns and not any(
        re.search(r"\\[1-9]|\(\?\([1-9]", p.pattern) for p in patterns
    ):
        try:
            combined = re.compile(
                "|".join(f"(?:{p.pattern})" for p in patterns)
            )
        except re.error:
            combined = None

    tmp_ctx = tempfile.TemporaryDirectory(prefix="microkernel-runner-")
    work_dir = Path(tmp_ctx.name)
    proc: subprocess.Popen[str] | None = None
    t: threading.Thread | None = None
    matched = [False] * len(patterns)
    matched_lines: list[str | None] = [None] * len(patterns)
    success = threading.Event()
    fatal_event = threading.Event()
    halt_seen = threading.Event()
    fatal_info: dict[str, object] = {"reason": None, "at": 0.0}
    state_lock = threading.Lock()
    spawned: dict[int, str] = {}
    zombies: dict[int, str] = {}
    fail_lines: list[str] = []
    crash_rips: list[str] = []
    crash_cr2s: list[str] = []
    tail: list[str] = []
    start_ts = time.monotonic()
    last_activity = [start_ts]
    result: str | None = None
    timed_out = False

    def reader():
        assert proc is not None and proc.stdout is not None
        try:
            for line in proc.stdout:
                last_activity[0] = time.monotonic()
                if decoder is not None and decoder.feed_line(line):
                    if (
                        not dump_only
                        and all(matched)
                        and (not args.wait_cov or decoder.complete)
                    ):
                        success.set()
                    continue
                sys.stdout.write(line)
                sys.stdout.flush()
                tail.append(line)
                del tail[:-200]
                m_sp = _SPAWN_RE.search(line)
                if m_sp:
                    with state_lock:
                        spawned[int(m_sp.group(2))] = m_sp.group(1)
                m_zm = _ZOMBIE_RE.search(line)
                if m_zm:
                    with state_lock:
                        zombies[int(m_zm.group(1))] = m_zm.group(2)
                m_rip = _RIP_RE.search(line)
                if m_rip:
                    crash_rips.append(m_rip.group(1))
                m_cr2 = _CR2_RE.search(line)
                if m_cr2:
                    crash_cr2s.append(m_cr2.group(1))
                if _FAIL_LINE_RE.search(line):
                    fail_lines.append(line)
                line_expected = False
                if combined is None or combined.search(line):
                    for i, pat in enumerate(patterns):
                        if pat.search(line):
                            line_expected = True
                            if not matched[i]:
                                matched[i] = True
                                matched_lines[i] = line.strip()
                if (
                    not dump_only
                    and all(matched)
                    and (
                        not args.wait_cov
                        or (decoder is not None and decoder.complete)
                    )
                ):
                    success.set()
                    continue
                if fail_fast and not line_expected:
                    for fpat in _FATAL_PATTERNS:
                        if fpat.search(line):
                            if fatal_info["reason"] is None:
                                fatal_info["reason"] = line.strip()
                                fatal_info["at"] = time.monotonic()
                                fatal_event.set()
                            if "system halted" in line:
                                halt_seen.set()
                            break
                    if (
                        fail_on_fail
                        and _FAIL_LINE_RE.search(line)
                        and fatal_info["reason"] is None
                    ):
                        fatal_info["reason"] = line.strip()
                        fatal_info["at"] = time.monotonic()
                        fatal_event.set()
                        halt_seen.set()
        except (ValueError, OSError):
            pass

    try:
        try:
            cmd = build_cmd(args, work_dir)
        except (OSError, subprocess.CalledProcessError) as exc:
            if args.arch == "arm64":
                print(f"[FAIL] boot.arm64 image preparation failed: {exc}")
            else:
                print(f"[test_runner] error: {exc}", file=sys.stderr)
            return 1
        print(f"[test_runner] {' '.join(cmd)}")

        proc = subprocess.Popen(
            cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            stdin=subprocess.DEVNULL, text=True, errors="replace",
        )
        start_ts = time.monotonic()
        last_activity[0] = start_ts
        t = threading.Thread(target=reader, daemon=True)
        t.start()

        deadline = start_ts + args.timeout
        while time.monotonic() < deadline:
            if success.is_set():
                result = "PASS"
                break
            if fatal_event.is_set():
                # Allow a brief window for register dump lines to flush after
                # '!!! kernel exception' before terminating QEMU.
                elapsed_fatal = time.monotonic() - float(fatal_info["at"])
                if halt_seen.is_set() or elapsed_fatal >= 0.5:
                    elapsed = time.monotonic() - start_ts
                    result = (
                        f"FAIL (fatal serial output after {elapsed:.1f}s: "
                        f"{fatal_info['reason']})"
                    )
                    break
            if proc.poll() is not None:
                result = "FAIL (qemu exited early, rc=%s)" % proc.returncode
                break
            if (
                not dump_only
                and fail_fast
                and not args.wait_cov
                and time.monotonic() - last_activity[0] >= 10.0
            ):
                with state_lock:
                    spawned_snap = list(spawned.items())
                    zombies_snap = set(zombies)
                if (
                    len(spawned_snap) >= 15
                    and any(name == "stresstest" for _, name in spawned_snap)
                    and all(
                        pid in zombies_snap
                        for pid, name in spawned_snap
                        if name not in _CORE_SERVERS
                    )
                ):
                    elapsed = time.monotonic() - start_ts
                    result = (
                        f"FAIL (all boot tests exited after {elapsed:.1f}s "
                        "with missing expectations)"
                    )
                    break
            time.sleep(0.05)

        timed_out = result is None
        if timed_out:
            result = "FAIL (timeout after %.0fs)" % args.timeout
    finally:
        if proc is not None and proc.poll() is None:
            proc.send_signal(signal.SIGTERM)
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait(timeout=5)
        if t is not None:
            t.join(timeout=5)
        tmp_ctx.cleanup()

    missing = [expects[i] for i, m in enumerate(matched) if not m]
    if decoder is not None:
        print(
            f"[test_runner] captured {len(decoder.saved_files)} .profraw "
            f"files in {args.cov_out}"
        )
        if decoder.errors:
            print(
                f"[test_runner] coverage decode errors: {decoder.errors}",
                file=sys.stderr,
            )
            return 1
    if (
        dump_only
        and not fatal_event.is_set()
        and (timed_out or proc.returncode == 0)
    ):
        print(f"[test_runner] DUMP complete ({args.timeout:.1f}s)")
        return 0
    if success.is_set():
        if len(patterns) <= 5:
            for pat_str, mline in zip(expects, matched_lines):
                print(f"[test_runner] MATCH ({pat_str}): {mline}")
        print(f"[test_runner] PASS: all {len(patterns)} expectations matched")
        return 0
    print(f"[test_runner] {result}")
    print(f"[test_runner] missing expectations: {missing}")
    if args.wait_cov and (decoder is None or not decoder.complete):
        print("[test_runner] missing @@COV_COMPLETE@@ coverage marker")
    if args.arch == "arm64":
        kernel_elf = Path(args.kernel).resolve()
    else:
        iso_p = Path(args.iso).resolve()
        kname = (
            "kernel-test.elf"
            if "microkernel-test" in iso_p.name
            else "kernel.elf"
        )
        kernel_elf = iso_p.parent / kname
    _print_crash_diagnostics(
        args.arch,
        kernel_elf,
        spawned,
        zombies,
        fail_lines,
        crash_rips,
        crash_cr2s,
    )
    print("[test_runner] --- last serial output ---")
    for line in tail[-60:]:
        sys.stdout.write("    " + line)
    return 1


if __name__ == "__main__":
    sys.exit(main())
