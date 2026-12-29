##
# @file     test_qemu_harness.py
# @brief    Unit tests for the unified QEMU serial test harness
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Unit tests for tests/test_runner.py."""

# need:: VER_DOCS_0005

from __future__ import annotations

import contextlib
import io
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tests"))

import test_runner  # noqa: E402


class QemuHarnessTests(unittest.TestCase):
    """Exercise manifest parsing, defaults, images, and diagnostics."""

    def test_manifest_tag_filtering(self) -> None:
        lines = [
            "# comment",
            "",
            "@x86-64 x86-pattern",
            "@arm64 arm-pattern",
            "shared-pattern",
            "@x86-64 inline # regex",
        ]
        self.assertEqual(
            test_runner.parse_expect_lines(lines, "x86-64", "test"),
            ["x86-pattern", "shared-pattern", "inline # regex"],
        )
        self.assertEqual(
            test_runner.parse_expect_lines(lines, "arm64", "test"),
            ["arm-pattern", "shared-pattern"],
        )
        for bad in (
            "@bogus value",
            "@x86-64 @arm64 both",
            "@x86-64 @x86-64 duplicate",
            "@arm64 ",
        ):
            with self.assertRaises(ValueError):
                test_runner.parse_expect_lines([bad], "arm64", "test")

    def test_argument_defaults(self) -> None:
        args = test_runner.build_arg_parser().parse_args([])
        self.assertTrue(args.fail_on_fail)
        self.assertFalse(args.no_fail_fast)
        self.assertIsNone(args.blk_img)
        self.assertEqual(args.arch, "x86-64")
        no_fail = test_runner.build_arg_parser().parse_args(
            ["--no-fail-on-fail"]
        )
        self.assertFalse(no_fail.fail_on_fail)
        no_fast = test_runner.build_arg_parser().parse_args(
            ["--no-fail-fast"]
        )
        self.assertTrue(no_fast.no_fail_fast)
        dump = test_runner.build_arg_parser().parse_args(["--dump", "2"])
        self.assertEqual(dump.dump, 2.0)

    def test_expected_fail_line(self) -> None:
        patterns = [re.compile(r"\[FAIL\] unsupported CPU")]
        self.assertTrue(
            test_runner.is_expected_line(
                "[FAIL] unsupported CPU: baseline required", patterns
            )
        )
        self.assertFalse(
            test_runner.is_expected_line(
                "[FAIL] unexpected assertion", patterns
            )
        )

    def test_prepare_block_image_and_cmd(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp) / "run1"
            work.mkdir()
            image = test_runner.prepare_block_image(None, work)
            self.assertIsNotNone(image)
            assert image is not None
            self.assertEqual(image, work / "test-blk.img")
            self.assertEqual(image.stat().st_size, 2 * 1024 * 1024)

            self.assertIsNone(
                test_runner.prepare_block_image("none", work)
            )

            explicit = Path(tmp) / "nested" / "persist.img"
            created = test_runner.prepare_block_image(str(explicit), work)
            self.assertEqual(created, explicit)
            explicit.write_bytes(b"sentinel")
            reused = test_runner.prepare_block_image(str(explicit), work)
            self.assertEqual(reused, explicit)
            self.assertEqual(explicit.read_bytes(), b"sentinel")

            parser = test_runner.build_arg_parser()
            args_none = parser.parse_args(
                ["--arch", "x86-64", "--blk-img", "none"]
            )
            cmd_none = test_runner.build_cmd(args_none, work)
            self.assertNotIn("-drive", cmd_none)

            args_default = parser.parse_args(["--arch", "x86-64"])
            work2 = Path(tmp) / "run2"
            work2.mkdir()
            cmd_default = test_runner.build_cmd(args_default, work)
            self.assertTrue(
                any(str(work / "test-blk.img") in a for a in cmd_default)
            )
            cmd_other = test_runner.build_cmd(args_default, work2)
            self.assertTrue(
                any(str(work2 / "test-blk.img") in a for a in cmd_other)
            )
            self.assertNotEqual(cmd_default, cmd_other)

            args_explicit = parser.parse_args(
                ["--arch", "x86-64", "--blk-img", str(explicit)]
            )
            cmd_explicit = test_runner.build_cmd(args_explicit, work)
            self.assertTrue(
                any(str(explicit) in a for a in cmd_explicit)
            )

    def test_crash_diagnostics_label(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            kernel = Path(tmp) / "kernel-test.elf"
            kernel.write_bytes(b"fake")
            fake = subprocess.CompletedProcess(
                args=[], returncode=0, stdout="func\nfile.c:1\n", stderr=""
            )
            out = io.StringIO()
            with mock.patch.object(
                test_runner.shutil, "which", return_value="/bin/addr2line"
            ), mock.patch.object(
                test_runner.subprocess, "run", return_value=fake
            ), contextlib.redirect_stdout(out):
                test_runner._print_crash_diagnostics(
                    "x86-64",
                    kernel,
                    {},
                    {},
                    [],
                    ["ffffffff80000000"],
                    ["0"],
                )
            text = out.getvalue()
            self.assertIn("llvm-addr2line (kernel-test.elf):", text)
            self.assertIn("crash address: rip=0xffffffff80000000", text)

            out = io.StringIO()
            with mock.patch.object(
                test_runner.shutil, "which", return_value="/bin/addr2line"
            ), mock.patch.object(
                test_runner.subprocess, "run", return_value=fake
            ), contextlib.redirect_stdout(out):
                test_runner._print_crash_diagnostics(
                    "arm64",
                    kernel,
                    {},
                    {},
                    [],
                    ["ffff000000001000"],
                    ["10"],
                )
            self.assertIn("ELR=0xffff000000001000 FAR=0x10", out.getvalue())

    def test_write_dtb_mode(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "run.dtb"
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                rc = test_runner.main(
                    [
                        "--arch",
                        "arm64",
                        "--write-dtb",
                        str(path),
                        "--bootargs",
                        "init=sh",
                    ]
                )
            self.assertEqual(rc, 0)
            self.assertTrue(path.is_file())
            self.assertIn("[OK] boot.arm64 wrote DTB", out.getvalue())

            err = io.StringIO()
            with contextlib.redirect_stderr(err):
                rc = test_runner.main(
                    ["--arch", "x86-64", "--write-dtb", str(path)]
                )
            self.assertEqual(rc, 2)
            self.assertIn("--write-dtb requires --arch arm64", err.getvalue())


if __name__ == "__main__":
    ok = unittest.main(exit=False).result.wasSuccessful()
    raise SystemExit(0 if ok else 1)
