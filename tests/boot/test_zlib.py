##
# @file     test_zlib.py
# @brief    CTest check for sysroot zlib shared library ELF ABI and packaging
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Verify shared sysroot libz.so.1 ELF ABI, linkage, install, and boot.tar."""

# need:: VER_LIBC_0030 VER_LIBC_0034

from __future__ import annotations

import argparse
import subprocess
import sys
import tarfile
import unittest
from pathlib import Path

_SYSROOT = Path("build/x86-64/sysroot")
_BOOT_TAR = Path("build/x86-64/boot.tar")
_ROOT = Path(__file__).resolve().parents[2]
_PROJ_VER = (_ROOT / "config" / "PROJECT_VERSION").read_text().strip()
_LIBC_SONAME = f"libc.so.{_PROJ_VER.split('.')[0]}"
_ELF_MACHINE = "Advanced Micro Devices X86-64"
_READELF = "llvm-readelf"


class ZlibPackagingTests(unittest.TestCase):
    """Verify the shared libz.so.1 sysroot entry and its boot.tar entry."""

    def test_shared_elf_abi_and_linkage(self) -> None:
        libz = _SYSROOT / "usr" / "lib" / "libz.so.1"
        self.assertTrue(libz.is_file(), f"missing sysroot file {libz}")

        out = subprocess.check_output(
            [_READELF, "-h", "-d", str(libz)],
            text=True,
        )
        # AAELF64/x86-64 SysV shared-object ABI: ET_DYN, target machine, and the
        # SONAME plus libc.so DT_NEEDED resolved through /boot/ld.so.
        self.assertIn("DYN (Shared object file)", out)
        self.assertIn(_ELF_MACHINE, out)
        self.assertIn("SONAME", out)
        self.assertIn(f"Shared library: [{_LIBC_SONAME}]", out)

    def test_sysroot_symlink_and_boot_tar(self) -> None:
        lib_dir = _SYSROOT / "usr" / "lib"
        for ext in ("so", "a"):
            raw = lib_dir / f"libz.{ext}"
            maj = lib_dir / f"libz.{ext}.1"
            minor = lib_dir / f"libz.{ext}.1.3"
            full = lib_dir / f"libz.{ext}.1.3.1"
            self.assertTrue(full.is_file() and not full.is_symlink(), full)
            self.assertEqual(raw.readlink(), Path(f"libz.{ext}.1"))
            self.assertEqual(maj.readlink(), Path(f"libz.{ext}.1.3"))
            self.assertEqual(minor.readlink(), Path(f"libz.{ext}.1.3.1"))

        self.assertTrue(_BOOT_TAR.is_file(), f"missing {_BOOT_TAR}")
        with tarfile.open(_BOOT_TAR, "r") as tf:
            members = {m.name for m in tf.getmembers() if m.isfile()}
        self.assertIn("libz.so.1", members, "missing libz.so.1 from boot.tar")


def main() -> int:
    global _SYSROOT, _BOOT_TAR, _ELF_MACHINE, _READELF
    ap = argparse.ArgumentParser()
    ap.add_argument("--sysroot", default=str(_SYSROOT))
    ap.add_argument("--boot-tar", default=str(_BOOT_TAR))
    ap.add_argument("--elf-machine", default=_ELF_MACHINE)
    ap.add_argument("--readelf", default=_READELF)
    args, _ = ap.parse_known_args()
    _SYSROOT = Path(args.sysroot)
    _BOOT_TAR = Path(args.boot_tar)
    _ELF_MACHINE = args.elf_machine
    _READELF = args.readelf
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(
        ZlibPackagingTests
    )
    runner = unittest.TextTestRunner(verbosity=2)
    result = runner.run(suite)
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    sys.exit(main())
