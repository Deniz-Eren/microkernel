##
# @file     test_openssl.py
# @brief    CTest check for sysroot OpenSSL shared library ELF ABI and packaging
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Verify shared sysroot OpenSSL shared library ELF ABI and packaging."""

# need:: VER_LIBC_0031 VER_LIBC_0035

from __future__ import annotations

import argparse
import subprocess
import sys
import tarfile
import unittest
from pathlib import Path

_SYSROOT = Path("build/x86-64/sysroot")
_BOOT_TAR = Path("build/x86-64/boot.tar")
_ELF_MACHINE = "Advanced Micro Devices X86-64"
_READELF = "llvm-readelf"


class OpensslPackagingTests(unittest.TestCase):
    """Verify the shared OpenSSL sysroot entries and boot.tar entries."""

    def test_libcrypto_shared_elf_abi(self) -> None:
        libcrypto = _SYSROOT / "usr" / "lib" / "libcrypto.so.3"
        self.assertTrue(libcrypto.is_file(),
                        f"missing sysroot file {libcrypto}")

        out = subprocess.check_output(
            [_READELF, "-h", "-d", str(libcrypto)],
            text=True,
        )
        # AAELF64/x86-64 SysV shared-object ABI: ET_DYN, target machine, and the
        # SONAME plus libc.so DT_NEEDED resolved through /boot/ld.so.
        self.assertIn("DYN (Shared object file)", out)
        self.assertIn(_ELF_MACHINE, out)
        self.assertIn("SONAME", out)
        self.assertIn("Shared library: [libc.so]", out)

    def test_libssl_shared_elf_abi(self) -> None:
        libssl = _SYSROOT / "usr" / "lib" / "libssl.so.3"
        self.assertTrue(libssl.is_file(), f"missing sysroot file {libssl}")

        out = subprocess.check_output(
            [_READELF, "-h", "-d", str(libssl)],
            text=True,
        )
        self.assertIn("DYN (Shared object file)", out)
        self.assertIn(_ELF_MACHINE, out)
        self.assertIn("SONAME", out)
        self.assertIn("Shared library: [libcrypto.so.3]", out)
        self.assertIn("Shared library: [libc.so]", out)

    def test_sysroot_symlinks_and_boot_tar(self) -> None:
        crypto_link = _SYSROOT / "usr" / "lib" / "libcrypto.so"
        self.assertTrue(crypto_link.is_symlink(),
                        f"missing symlink {crypto_link}")
        self.assertEqual(crypto_link.readlink(), Path("libcrypto.so.3"))
        ssl_link = _SYSROOT / "usr" / "lib" / "libssl.so"
        self.assertTrue(ssl_link.is_symlink(), f"missing symlink {ssl_link}")
        self.assertEqual(ssl_link.readlink(), Path("libssl.so.3"))

        self.assertTrue(_BOOT_TAR.is_file(), f"missing {_BOOT_TAR}")
        with tarfile.open(_BOOT_TAR, "r") as tf:
            members = {m.name for m in tf.getmembers() if m.isfile()}
        self.assertIn("libcrypto.so.3", members, "missing libcrypto.so.3")
        self.assertIn("libssl.so.3", members, "missing libssl.so.3")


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
        OpensslPackagingTests
    )
    runner = unittest.TextTestRunner(verbosity=2)
    result = runner.run(suite)
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    sys.exit(main())
