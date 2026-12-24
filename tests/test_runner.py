##
# @file     test_runner.py
# @brief    Headless QEMU serial-output assertion harness for the boot ISO
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

# need:: VER_BOOT_0001 VER_BOOT_0002 VER_BOOT_0003 VER_BOOT_0004
# need:: VER_MEM_0001 VER_MEM_0002 VER_MEM_0003 VER_MEM_0004
# need:: VER_PROC_0001 VER_PROC_0002 VER_PROC_0003 VER_PROC_0004
# need:: VER_PROC_0005 VER_PROC_0006 VER_PROC_0007 VER_IPC_0001 VER_IPC_0002
# need:: VER_IPC_0003 VER_IPC_0004 VER_IPC_0005 VER_IPC_0006 VER_IPC_0007
# need:: VER_IPC_0008 VER_IPC_0009 VER_IPC_0011 VER_IPC_0012 VER_IPC_0013
# need:: VER_IPC_0019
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
--arch arm64) with KVM acceleration when /dev/kvm is available and automatic TCG
fallback, pipes the serial console to stdout, and asserts that an ordered list
of regex patterns appears on the serial line. Exits 0 on success.

Usage:
    test_runner.py [--arch x86-64|arm64]
                   [--iso build/x86-64/microkernel-test.iso] [--kernel
                   build/arm64/kernel-test.elf] [--timeout 120] --expect 'regex'
                   [--expect-file path] [--cov-out dir --wait-cov]
                   [--extra-qemu-arg '...']
"""
import argparse
from pathlib import Path
import re
import shlex
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time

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


def build_cmd(args, work_dir: Path | None = None):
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
        # The raspi4b boot needs the raw .img binary, a DTB with the RAM and
        # initrd reservation nodes, and the boot.tar bootfs window (the same
        # preparation as the boot.arm64 CTest).
        import sys as _sys

        _sys.path.insert(0, str(_ROOT / "tests" / "boot"))
        from test_arm64_boot import build_test_dtb

        kernel_path = Path(args.kernel)
        stage_dir = work_dir if work_dir is not None else kernel_path.parent
        kernel_img = stage_dir / f"{kernel_path.stem}.img"
        subprocess.run(
            ["llvm-objcopy", "-O", "binary", str(kernel_path),
             str(kernel_img)],
            check=True,
            capture_output=True,
            text=True,
        )
        dtb = stage_dir / "test-runner-arm64.dtb"
        build_test_dtb(dtb)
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
    if args.blk_img != "none":
        blk_path = Path(args.blk_img)
        if not blk_path.exists():
            blk_path.parent.mkdir(parents=True, exist_ok=True)
            blk_path.write_bytes(b"\x00" * (2 * 1024 * 1024))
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
    for extra in args.extra_qemu_arg:
        cmd.extend(shlex.split(extra))
    return cmd


def _load_expect_file(path: str) -> list[str]:
    p = Path(path)
    if not p.is_file():
        print(
            f"[test_runner] error: expect file not found: {path}\n"
            "  Note: inside the container, use a path inside the repository "
            "(mounted at /workspace), not host /tmp.",
            file=sys.stderr,
        )
        raise SystemExit(2)
    loaded = []
    with p.open("r", encoding="utf-8") as fh:
        for raw in fh:
            line = raw.strip()
            if not line or line.startswith("#"):
                continue
            loaded.append(line)
    return loaded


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
                    print(f"[test_runner] llvm-addr2line ({kname}):")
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


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--arch", default="x86-64")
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
        "--no-fail-fast",
        action="store_true",
        help="Do not abort early on kernel exception, halt, or PANIC lines.",
    )
    ap.add_argument(
        "--fail-on-fail",
        action="store_true",
        help="Abort early when any Ring 3 [FAIL] line appears on serial.",
    )
    ap.add_argument(
        "--blk-img",
        default=None,
        help="Block device image (default: build/<arch>/test-blk.img).",
    )
    ap.add_argument(
        "-v",
        "--verbose",
        action="store_true",
        help="Stream serial output live (default on x86-64; for CLI parity).",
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
    args = ap.parse_args()
    if args.boot_tar is None:
        args.boot_tar = str(Path(args.kernel).with_name("boot.tar"))
    if args.blk_img is None:
        args.blk_img = str(
            _ROOT / "build" / args.arch / "test-blk.img"
        )

    dump_only = args.dump > 0.0
    expects = [] if dump_only else list(args.expect)
    if not dump_only:
        for ef in args.expect_file:
            expects.extend(_load_expect_file(ef))
    if (
        not dump_only
        and not expects
        and not args.expect_file
        and args.arch == "arm64"
    ):
        # The arm64 boot suite mirrors the x86-64 qemu-expects.txt verdicts in
        # tests/boot/test_arm64_boot.py, so that tuple is the default full
        # expectation set for arm64 test_runner runs (coverage parity).
        import sys as _sys

        _sys.path.insert(0, str(_ROOT / "tests" / "boot"))
        from test_arm64_boot import EXPECTATIONS as _ARM64_EXPECTATIONS

        expects = list(_ARM64_EXPECTATIONS)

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
                if not args.no_fail_fast and not line_expected:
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
                        args.fail_on_fail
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
        cmd = build_cmd(args, Path(tmp_ctx.name))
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
                and not args.no_fail_fast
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
