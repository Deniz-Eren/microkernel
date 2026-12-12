##
# @file     test_openssh.py
# @brief    CTest check for sysroot OpenSSH dynamic ELF ABI and packaging
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Verify OpenSSH dynamic ELF ABI, 4 KiB PT_LOAD alignment, and packaging."""

# need:: VER_IPC_0014

from __future__ import annotations

import argparse
import re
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

_BINARIES = (
    ("usr/sbin/sshd", "sshd"),
    ("usr/sbin/sshd-session", "sshd-session"),
    ("usr/bin/ssh-keygen", "ssh-keygen"),
)


class OpenSshPackagingTests(unittest.TestCase):
    """Verify sysroot OpenSSH binaries, AAELF64/SysV PIE ABI, and boot.tar."""

    def test_dynamic_linkage_alignment_and_sysroot(self) -> None:
        for rel_path, _boot_name in _BINARIES:
            bin_path = _SYSROOT / rel_path
            self.assertTrue(
                bin_path.is_file(), f"missing sysroot file {bin_path}"
            )
            out = subprocess.check_output(
                [_READELF, "-h", "-l", "-d", str(bin_path)],
                text=True,
            )
            self.assertIn("Class:                             ELF64", out)
            self.assertIn("Type:                              DYN", out)
            self.assertIn(_ELF_MACHINE, out)
            self.assertIn("INTERP", out)
            self.assertIn("/boot/ld.so", out)
            self.assertIn(f"Shared library: [{_LIBC_SONAME}]", out)
            self.assertIn("Shared library: [libcrypto.so.3]", out)
            self.assertIn("Shared library: [libz.so.1]", out)
            self.assertNotIn("(TEXTREL)", out)

            load_lines = [
                line.strip()
                for line in out.splitlines()
                if line.strip().startswith("LOAD ")
            ]
            self.assertGreaterEqual(
                len(load_lines),
                2,
                f"expected >= 2 PT_LOAD segments in {bin_path}",
            )
            for line in load_lines:
                self.assertNotIn(
                    " RWE ",
                    line,
                    f"W^X violation (RWE PT_LOAD) in {bin_path}: {line}",
                )
                if _ELF_MACHINE == "AArch64":
                    self.assertTrue(
                        re.search(r"\b0x1000$", line) is not None,
                        f"expected 4 KiB PT_LOAD alignment in {bin_path}: "
                        f"{line}",
                    )

    def test_boot_tar_entries(self) -> None:
        self.assertTrue(_BOOT_TAR.is_file(), f"missing {_BOOT_TAR}")
        with tarfile.open(_BOOT_TAR, "r") as tf:
            members = {m.name for m in tf.getmembers() if m.isfile()}
        for _rel_path, boot_name in _BINARIES:
            self.assertIn(
                boot_name, members, f"missing {boot_name} from boot.tar"
            )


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
        OpenSshPackagingTests
    )
    runner = unittest.TextTestRunner(verbosity=2)
    result = runner.run(suite)
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    sys.exit(main())
