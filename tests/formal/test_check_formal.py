##
# @file     test_check_formal.py
# @brief    Unit tests for tools/formal/check_formal.py and llvm-lean checks
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Unit tests for `tools/formal/check_formal.py`."""

# need:: VER_DOCS_0010 VER_DOCS_0011

from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "formal"))

from check_formal import (  # noqa: E402
    check_llvm_lean_fail_closed,
    check_manifest_audit,
    check_needs_json,
    check_no_sorry,
    check_source_clean,
)


class CheckFormalTests(unittest.TestCase):
    def test_no_sorry_and_source_clean_are_falsifiable(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "Ok.lean").write_text(
                "-- sorry in comment is fine\ntheorem t : True := trivial\n",
                encoding="utf-8",
            )
            self.assertEqual(check_no_sorry(root), [])
            (root / "Nested.lean").write_text(
                "/- outer /- inner sorry -/ still -/ theorem ok : True := "
                "trivial\n",
                encoding="utf-8",
            )
            self.assertEqual(check_no_sorry(root), [])
            (root / "Bad.lean").write_text(
                "-- note /-\ntheorem bad : False := by sorry\n",
                encoding="utf-8",
            )
            self.assertEqual(len(check_no_sorry(root)), 1)
            (root / "BadAdmit.lean").write_text(
                "/- comment -/ theorem bad2 : False := by admit\n",
                encoding="utf-8",
            )
            self.assertEqual(len(check_no_sorry(root)), 2)

            self.assertEqual(check_source_clean(root), [])
            (root / ".lake").mkdir()
            (root / "watchdog.ll").write_text("", encoding="utf-8")
            nested = root / "Design" / "Kernel" / "__pycache__"
            nested.mkdir(parents=True)
            (root / "Design" / "Kernel" / "stale.ll").write_text(
                "", encoding="utf-8"
            )
            (root / "Design" / "Kernel" / "x_vectors.h").write_text(
                "", encoding="utf-8"
            )
            (root / "Design" / "Kernel" / "stale.olean").write_text(
                "", encoding="utf-8"
            )
            clean_errs = check_source_clean(root)
            self.assertEqual(len(clean_errs), 6)
            self.assertEqual(
                sum(1 for e in clean_errs if e.endswith("formal/watchdog.ll")),
                1,
            )

    def test_needs_json_schema_and_swr_completeness(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            bad_json = root / "bad.json"
            bad_json.write_text('{"project": "other"}', encoding="utf-8")
            self.assertTrue(len(check_needs_json(bad_json)) > 0)

            mismatch = root / "mismatch.json"
            mismatch.write_text(
                '{"project":"microkernel","current_version":"1.0",'
                '"versions":{"1.0":{"needs_amount":2,"needs":{}}}}',
                encoding="utf-8",
            )
            self.assertTrue(len(check_needs_json(mismatch)) > 0)

            canonical = root / "Canonical"
            canonical.mkdir()
            (canonical / "Sample.lean").write_text(
                '-- id := "SWR_BOOT_9997"\n'
                'def sample := { id := "SWR_BOOT_9998" }\n',
                encoding="utf-8",
            )
            design = root / "Design"
            design.mkdir()
            (design / "WatchdogSpec.lean").write_text(
                'def internal := { id := "SWR_BOOT_9995" }\n',
                encoding="utf-8",
            )
            valid_json = root / "valid.json"
            valid_json.write_text(
                '{"project":"microkernel","current_version":"1.0",'
                '"versions":{"1.0":{"needs_amount":2,'
                '"needs":{"SWR_BOOT_9998":{"id":"SWR_BOOT_9998"},'
                '"SWR_BOOT_9995":{"id":"SWR_BOOT_9995"}}}}}',
                encoding="utf-8",
            )
            self.assertEqual(
                check_needs_json(
                    valid_json, specs_roots=[canonical, design]
                ),
                [],
            )

            missing_json = root / "needs.json"
            missing_json.write_text(
                '{"project":"microkernel","current_version":"1.0",'
                '"versions":{"1.0":{"needs_amount":0,"needs":{}}}}',
                encoding="utf-8",
            )
            errs = check_needs_json(
                missing_json, specs_roots=[canonical, design]
            )
            self.assertEqual(len(errs), 2)
            self.assertIn("SWR_BOOT_9998", errs[0])
            self.assertIn("Canonical/", errs[0])
            self.assertIn("SWR_BOOT_9995", errs[1])
            self.assertIn("Design/", errs[1])

            nested_dir = canonical / "POSIX2024"
            nested_dir.mkdir()
            (nested_dir / "Trace.lean").write_text(
                'def nested := { id := "SWR_BOOT_9996" }\n',
                encoding="utf-8",
            )
            nested_errs = check_needs_json(
                valid_json, specs_roots=[canonical, design]
            )
            self.assertEqual(len(nested_errs), 1)
            self.assertIn("SWR_BOOT_9996", nested_errs[0])

    def test_declarative_manifest_audit_detects_drift_and_missing(self) -> None:
        manifest = (
            ROOT
            / "docs"
            / "skills"
            / "arm64-bcm2711-hw"
            / "references"
            / "arm64-bcm2711-manifest.tsv"
        )
        real_spec = (
            ROOT / "formal" / "Canonical" / "BCM2711" / "PMWatchdog.lean"
        )
        self.assertEqual(check_manifest_audit(real_spec, manifest), [])

        with tempfile.TemporaryDirectory() as tmp:
            tmp_dir = Path(tmp)
            orig = real_spec.read_text(encoding="utf-8")
            drifted = orig.replace("0x5A000000#32", "0x5B000000#32").replace(
                "0x000FFFFF#32", "0x0007FFFF#32"
            ).replace(
                "def pmRstcAddr : BitVec 64 := pmBase + pmRstcOffset",
                "def pmRstcAddr : BitVec 64 := 0xDEADBEEF#64",
            )
            drifted_spec = tmp_dir / "PMWatchdog.lean"
            drifted_spec.write_text(drifted, encoding="utf-8")
            errors = check_manifest_audit(drifted_spec, manifest)
            self.assertEqual(len(errors), 3)

            no_tags = tmp_dir / "NoTags.lean"
            no_tags.write_text("def x : Nat := 1\n", encoding="utf-8")
            self.assertEqual(len(check_manifest_audit(no_tags, manifest)), 1)

            bad_row = tmp_dir / "BadRow.lean"
            bad_row.write_text(
                "-- manifest:: NO_SUCH_ROW\ndef x : Nat := 1\n",
                encoding="utf-8",
            )
            self.assertEqual(len(check_manifest_audit(bad_row, manifest)), 1)

            malformed = tmp_dir / "Malformed.lean"
            malformed.write_text(
                "-- manifest:: BCM2711_PM_BASE\n"
                "def pmBase : BitVec 64 := 0xFE100000#64\n"
                "-- manifest::\n"
                "-- manifest:: BAD-ROW\n"
                "-- manifest:: BCM2711_PM_BASE A B\n",
                encoding="utf-8",
            )
            mal_errs = check_manifest_audit(malformed, manifest)
            self.assertEqual(len(mal_errs), 3)

    def test_llvm_lean_fail_closed_check_is_falsifiable(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            fake_ok = Path(tmp) / "fake_llvm_lean.sh"
            fake_ok.write_text("#!/bin/sh\nexit 0\n", encoding="utf-8")
            fake_ok.chmod(0o755)
            errors = check_llvm_lean_fail_closed(fake_ok)
            self.assertTrue(len(errors) >= 19)

            fake_leak = Path(tmp) / "fake_leak.sh"
            fake_leak.write_text(
                '#!/bin/sh\ntouch "$4"\nexit 1\n', encoding="utf-8"
            )
            fake_leak.chmod(0o755)
            leak_errors = check_llvm_lean_fail_closed(fake_leak)
            self.assertTrue(len(leak_errors) >= 19)
            self.assertTrue(any("wrote output file" in e for e in leak_errors))

        real_exe = ROOT / "build" / "formal" / "llvm-lean"
        if real_exe.is_file():
            self.assertEqual(check_llvm_lean_fail_closed(real_exe), [])


if __name__ == "__main__":
    unittest.main()
