##
# @file     test_blk_persist.py
# @brief    Verify Ring 3 /dev/blk sector persistence across QEMU cold reboots
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Verify /dev/blk sector persistence across two QEMU restarts.

The test runs on both architectures: x86-64 boots the ISO with a virtio-blk PCI
disk and arm64 boots the kernel with a raw ``-drive if=sd`` SD image served by
the BCM2711 EMMC2/SDHCI windows.
"""

# need:: VER_IPC_0008

from __future__ import annotations

import argparse
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
_ISO = ROOT / "build" / "x86-64" / "microkernel.iso"
_KERNEL = ROOT / "build" / "arm64" / "kernel.elf"


class BlkPersistenceTests(unittest.TestCase):
    """Cold-reboot persistence tests over a raw QEMU block device image."""

    def _boot(self, arch: str, img: Path, timeout: str,
              *expects: str) -> subprocess.CompletedProcess[str]:
        cmd = [
            sys.executable,
            str(ROOT / "tests" / "test_runner.py"),
            "--arch",
            arch,
            "--blk-img",
            str(img),
            "--timeout",
            timeout,
        ]
        if arch == "x86-64":
            cmd.extend(["--iso", str(_ISO)])
        else:
            cmd.extend(["--kernel", str(_KERNEL)])
        for expect in expects:
            cmd.extend(["--expect", expect])
        return subprocess.run(cmd, capture_output=True, text=True)

    def test_sector_persistence_across_qemu_restarts(self) -> None:
        with tempfile.TemporaryDirectory() as tmpdir:
            img = Path(tmpdir) / "persist.img"
            img.write_bytes(b"\x00" * (2 * 1024 * 1024))
            arch = _ARCH
            timeout = "180" if arch == "x86-64" else "900"

            # Boot #1: fresh zeroed disk -> writes gen=1 sentinel to LBA 0.
            p1 = self._boot(
                arch,
                img,
                timeout,
                r"\[OK\] blkdrv registered /dev/blk",
                r"blktest /dev/blk sector read/write and hardware IRQ pulses"
                r" verified \(gen=1 ",
            )
            self.assertEqual(
                p1.returncode,
                0,
                f"Boot #1 failed:\n{p1.stdout}\n{p1.stderr}",
            )

            # Confirm raw host disk image contains MKBLK_PERSIST_V1 + gen=1.
            sector0 = img.read_bytes()[:24]
            self.assertEqual(sector0[:16], b"MKBLK_PERSIST_V1")
            gen, csum = struct.unpack("<II", sector0[16:24])
            self.assertEqual(gen, 1)
            self.assertEqual(csum, 1 ^ 0xA55A1234)

            # Boot #2: cold reboot on SAME image -> must observe gen=1 on disk.
            p2 = self._boot(
                arch,
                img,
                timeout,
                r"blktest verified cross-reboot sector persistence \(gen=1\)",
                r"blktest /dev/blk sector read/write and hardware IRQ pulses"
                r" verified \(gen=2 ",
            )
            self.assertEqual(
                p2.returncode,
                0,
                f"Boot #2 failed:\n{p2.stdout}\n{p2.stderr}",
            )


def main() -> int:
    global _ISO, _KERNEL, _ARCH
    ap = argparse.ArgumentParser()
    ap.add_argument("--iso", default=str(_ISO))
    ap.add_argument("--arch", default="x86-64")
    ap.add_argument("--kernel", default=str(_KERNEL))
    args, _ = ap.parse_known_args()
    _ISO = Path(args.iso)
    _KERNEL = Path(args.kernel)
    _ARCH = args.arch
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(
        BlkPersistenceTests
    )
    runner = unittest.TextTestRunner(verbosity=2)
    result = runner.run(suite)
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    sys.exit(main())
