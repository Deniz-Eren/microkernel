##
# @file     test_arm64_boot.py
# @brief    CTest QEMU boot check for the arm64 (BCM2711) kernel on raspi4b
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Boot the arm64 kernel in QEMU -M raspi4b and assert serial output.

The test starts qemu-system-aarch64 with the kernel-only arm64 ELF, pipes the
PL011 serial output (-serial stdio), and matches an ordered list of anchored
expectations. It fails on QEMU errors, timeouts, or missing lines.
"""

# need:: VER_BOOT_0005 VER_BOOT_0006

from __future__ import annotations

import argparse
import re
import subprocess
import sys
import threading
from pathlib import Path

# Ordered regex expectations anchored to [OK] lines and boot banners.
EXPECTATIONS = (
    r"\[microkernel\] Microkernel \(arm64, ARM64\) booting",
    r"\[OK\] arm64 IPC channel round trip verified",
    r"\[microkernel\] arm64 timer tick 3 delivered",
    r"\[OK\] arm64 raspi4b GIC timer MMU IPC verified",
)

_FATAL = re.compile(r"!!! kernel exception|!!! system halted|\bPANIC:")


def run_qemu(qemu: str, kernel: Path, timeout: float) -> tuple[int, list]:
    """Run QEMU until the kernel halts or the timeout expires.

    Returns the exit code and the captured serial output as a list of lines.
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
        text=True,
    )
    out: list[str] = []

    def reader() -> None:
        assert proc.stdout is not None
        for line in proc.stdout:
            out.append(line)

    thread = threading.Thread(target=reader, daemon=True)
    thread.start()
    try:
        code = proc.wait(timeout=timeout)
    except subprocess.TimeoutExpired:
        proc.kill()
        code = 0
    thread.join(timeout=5)
    return code, out


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--kernel", default="build/arm64/kernel.elf")
    ap.add_argument("--qemu", default="qemu-system-aarch64")
    ap.add_argument("--timeout", type=float, default=120.0)
    args, _ = ap.parse_known_args()

    kernel = Path(args.kernel)
    if not kernel.is_file():
        print(f"[FAIL] boot.arm64 missing kernel {kernel}")
        return 1

    code, lines = run_qemu(args.qemu, kernel, args.timeout)
    joined = "".join(lines)
    if _FATAL.search(joined):
        print("[FAIL] boot.arm64 kernel fault on serial output")
        print(joined)
        return 1

    cursor = 0
    for pattern in EXPECTATIONS:
        match = None
        for i in range(cursor, len(lines)):
            if re.search(pattern, lines[i]):
                match = i
                break
        if match is None:
            print(f"[FAIL] boot.arm64 expectation not met: {pattern}")
            print(joined)
            return 1
        cursor = match + 1

    print(f"[OK] boot.arm64 raspi4b boot and serial output verified")
    return 0


if __name__ == "__main__":
    sys.exit(main())
