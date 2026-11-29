##
# @file     test_arm64_boot.py
# @brief    CTest QEMU boot check for the arm64 (BCM2711) kernel on raspi4b
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Boot the arm64 kernel in QEMU -M raspi4b and assert serial output.

The test starts qemu-system-aarch64 with the arm64 kernel ELF, pipes the PL011
serial output (-serial stdio), and matches an ordered list of anchored
expectations. It terminates QEMU immediately once every expectation matches or a
fatal fault appears, and fails on QEMU errors, timeouts, or missing lines.
"""

# need:: VER_BOOT_0005 VER_BOOT_0006

from __future__ import annotations

import argparse
import re
import signal
import subprocess
import sys
import threading
import time
from pathlib import Path

# Ordered regex expectations anchored to [OK] lines and boot banners.
EXPECTATIONS = (
    r"\[microkernel\] Microkernel \(arm64, ARM64\) booting",
    r"\[OK\] arm64 IPC channel round trip verified",
    r"\[microkernel\] arm64 timer tick 3 delivered",
    r"\[OK\] arm64 raspi4b GIC timer MMU IPC verified",
)

_FATAL = re.compile(r"!!! kernel exception|!!! system halted|\bPANIC:")


def run_qemu(
    qemu: str, kernel: Path, timeout: float
) -> tuple[bool, bool, int, list[str]]:
    """Run QEMU until expectations match, a fault hits, or timeout expires.

    Returns (all_matched, fatal_seen, next_expected_idx, captured_lines).
    """
    cmd = [
        qemu,
        "-M",
        "raspi4b",
        "-kernel",
        str(kernel),
        "-serial",
        "stdio",
        "-display",
        "none",
        "-no-reboot",
    ]
    proc = subprocess.Popen(
        cmd,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        stdin=subprocess.DEVNULL,
        text=True,
        errors="replace",
    )
    compiled = [re.compile(pat) for pat in EXPECTATIONS]
    out: list[str] = []
    state = {"cursor": 0, "fatal": False}
    done = threading.Event()

    def reader() -> None:
        assert proc.stdout is not None
        try:
            for line in proc.stdout:
                out.append(line)
                if _FATAL.search(line):
                    state["fatal"] = True
                    done.set()
                    return
                idx = state["cursor"]
                if idx < len(compiled) and compiled[idx].search(line):
                    state["cursor"] = idx + 1
                    if state["cursor"] >= len(compiled):
                        done.set()
                        return
        except (ValueError, OSError):
            pass

    thread = threading.Thread(target=reader, daemon=True)
    thread.start()

    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if done.is_set() or proc.poll() is not None:
            break
        time.sleep(0.05)

    if proc.poll() is None:
        proc.send_signal(signal.SIGTERM)
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait(timeout=5)

    thread.join(timeout=2)
    matched_all = state["cursor"] >= len(compiled) and not state["fatal"]
    return matched_all, bool(state["fatal"]), int(state["cursor"]), out


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--kernel", default="build/arm64/kernel.elf")
    ap.add_argument("--qemu", default="qemu-system-aarch64")
    ap.add_argument("--timeout", type=float, default=30.0)
    args, _ = ap.parse_known_args()

    kernel = Path(args.kernel)
    if not kernel.is_file():
        print(f"[FAIL] boot.arm64 missing kernel {kernel}")
        return 1

    ok, fatal, cursor, lines = run_qemu(args.qemu, kernel, args.timeout)
    joined = "".join(lines)
    if fatal or _FATAL.search(joined):
        print("[FAIL] boot.arm64 kernel fault on serial output")
        print(joined)
        return 1

    if not ok:
        pattern = EXPECTATIONS[min(cursor, len(EXPECTATIONS) - 1)]
        print(f"[FAIL] boot.arm64 expectation not met: {pattern}")
        print(joined)
        return 1

    print("[OK] boot.arm64 raspi4b boot and serial output verified")
    return 0


if __name__ == "__main__":
    sys.exit(main())
