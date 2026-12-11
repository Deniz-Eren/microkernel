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

import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "formal"))

from check_formal import (  # noqa: E402
    check_formal_coverage,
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
            (root / "coverage-lean.json").write_text("", encoding="utf-8")
            (root / "formal-meta.json").write_text("", encoding="utf-8")
            (root / "formal-coverage.txt").write_text("", encoding="utf-8")
            clean_errs = check_source_clean(root)
            self.assertEqual(len(clean_errs), 9)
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

    def test_formal_coverage_report_and_hard_fail_invariants(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            repo = Path(tmp)
            # Create minimal manifests, C tree, tests, and formal tree.
            arm_tsv = (
                repo
                / "docs/skills/arm64-bcm2711-hw/references/"
                "arm64-bcm2711-manifest.tsv"
            )
            arm_tsv.parent.mkdir(parents=True)
            arm_tsv.write_text(
                "BCM2711\tSec1\tROW_A\treg\tGRP_PM\t0x10\thttp://x\n"
                "BCM2711\tSec1\tROW_B\treg\tGRP_PM\t0x20\thttp://x\n",
                encoding="utf-8",
            )
            usb_tsv = (
                repo / "docs/skills/usb-device-host/references/usb-manifest.tsv"
            )
            usb_tsv.parent.mkdir(parents=True)
            usb_tsv.write_text(
                "USB20\tCh9\tUSB_R1\treg\tUSB_CH9\t0x1\thttp://x\n",
                encoding="utf-8",
            )
            posix_tsv = repo / "tests/posix/issue8-manifest.tsv"
            posix_tsv.parent.mkdir(parents=True)
            posix_tsv.write_text(
                "XBD\tsys/mman.h\theader\tBASE\thttp://x\n"
                "XSH\tkill\tfunction\tBASE\thttp://x\n"
                "XCU\tkill\tutility\tXSI\thttp://x\n",
                encoding="utf-8",
            )

            c_file = repo / "kernel/arch/arm64/demo.c"
            c_file.parent.mkdir(parents=True)
            c_file.write_text("void demo(void) {}\n", encoding="utf-8")
            hyph_c = repo / "bin/sshd-setup.c"
            hyph_c.parent.mkdir(parents=True)
            hyph_c.write_text(
                "int main(void) { return 0; }\n", encoding="utf-8"
            )

            test_c = repo / "tests/kernel/arch/arm64/test_demo.c"
            test_c.parent.mkdir(parents=True)
            test_c.write_text(
                "#include <kernel/arch/arm64/demo_vectors.h>\n",
                encoding="utf-8",
            )

            fsrc = repo / "formal"
            canon_dir = fsrc / "Canonical/BCM2711"
            canon_dir.mkdir(parents=True)
            (canon_dir / "Demo.lean").write_text(
                "-- manifest:: ROW_A\ndef rowA : Nat := 0x10\n"
                "-- manifest:: XBD:sys/mman.h\ndef mmanFlag : Nat := 1\n",
                encoding="utf-8",
            )
            des_dir = fsrc / "Design/Kernel/Arch/Arm64"
            des_dir.mkdir(parents=True)
            for sfx in (
                "Spec",
                "Model",
                "Proof",
                "IRProof",
                "ExportVectors",
            ):
                (des_dir / f"Demo{sfx}.lean").write_text(
                    "-- stub\n", encoding="utf-8"
                )
            bin_dir = fsrc / "Design/Bin"
            bin_dir.mkdir(parents=True)
            (bin_dir / "SshdSetupSpec.lean").write_text(
                "-- stub\n", encoding="utf-8"
            )
            (bin_dir / "GhostOnlySpec.lean").write_text(
                "-- stub\n", encoding="utf-8"
            )

            fbuild = repo / "build/formal"
            hdr = fbuild / "vectors/kernel/arch/arm64/demo_vectors.h"
            hdr.parent.mkdir(parents=True)
            hdr.write_text(
                "#define DEMO_VECTOR_COUNT 4u\n"
                "#define DEMO_LEAN_TRACE_COUNT 12u\n",
                encoding="utf-8",
            )

            lean_cov_p = fbuild / "coverage-lean.json"
            lean_cov = {
                "canonical_predicates": ["Canonical.P1", "Canonical.P2"],
                "design_spec_predicates": ["Design.S1"],
                "proved_canonical_predicates": ["Canonical.P1"],
                "assumed_canonical_predicates": ["Canonical.P2"],
                "proved_design_spec_predicates": ["Design.S1"],
                "design_model_functions": ["Design.M1", "Design.M2"],
                "proof_referenced_model_functions": ["Design.M1"],
                "extracted_functions": [
                    "Extracted.Kernel.Arch.Arm64.Demo.f1",
                    "Extracted.Kernel.Arch.Arm64.Demo.f2",
                ],
                "ir_proved_extracted_functions": [
                    "Extracted.Kernel.Arch.Arm64.Demo.f1"
                ],
                "ir_proved_model_functions": ["Design.M1"],
                "proof_theorems": ["Design.Kernel.Arch.Arm64.DemoProof.t1"],
                "ir_proof_theorems": [
                    "Design.Kernel.Arch.Arm64.DemoIRProof.t_ir"
                ],
            }
            lean_cov_p.write_text(json.dumps(lean_cov), encoding="utf-8")

            needs_p = fbuild / "needs.json"
            needs_p.write_text(
                json.dumps(
                    {
                        "project": "microkernel",
                        "current_version": "1.0",
                        "versions": {
                            "1.0": {
                                "needs_amount": 2,
                                "needs": {
                                    "SWR_1": {
                                        "docname": "formal/Canonical/a.lean"
                                    },
                                    "SWR_2": {
                                        "docname": "formal/Design/b.lean"
                                    },
                                },
                            }
                        },
                    }
                ),
                encoding="utf-8",
            )

            meta_p = fbuild / "formal-meta.json"
            meta = {
                "llvm_lifts": [
                    {
                        "name": "demo",
                        "source": "kernel/arch/arm64/demo.c",
                        "lean_module": "Extracted.Kernel.Arch.Arm64.Demo",
                    }
                ],
                "vector_exports": [
                    {
                        "lean_module": (
                            "Design.Kernel.Arch.Arm64.DemoExportVectors"
                        ),
                        "output": "kernel/arch/arm64/demo_vectors.h",
                    }
                ],
            }
            meta_p.write_text(json.dumps(meta), encoding="utf-8")

            cov_sum = repo / "summary.txt"
            cov_sum.write_text(
                "/workspace/kernel/arch/arm64/demo.c 10 0 100.0% "
                "2 0 100.0% 20 1 95.00% 6 1 83.33%\n",
                encoding="utf-8",
            )

            report = fbuild / "formal-coverage.txt"
            errs = check_formal_coverage(
                repo,
                fsrc,
                fbuild,
                lean_cov_p,
                needs_p,
                meta_p,
                report_path=report,
                llvm_cov_summaries=[cov_sum],
            )
            self.assertEqual(errs, [])
            txt = report.read_text(encoding="utf-8")
            self.assertIn("manifest_arm64_bcm2711_rows: 1/2", txt)
            self.assertIn("manifest_posix_issue8_rows: 1/3", txt)
            self.assertIn("canonical_predicates_proved: 1/2", txt)
            self.assertIn("canonical_predicates_assumed: 1/2", txt)
            self.assertIn("design_modules_with_spec: 2/2", txt)
            self.assertIn("bin/sshd-setup.c: Spec=yes", txt)
            self.assertIn("extracted_functions_ir_proved: 1/2", txt)
            self.assertIn("exported_vector_headers_wired: 1/1", txt)
            self.assertIn("lines=95.00% branches=83.33%", txt)
            self.assertIn("Canonical.P2", txt)
            self.assertIn("Extracted.Kernel.Arch.Arm64.Demo.f2", txt)

            # Hard fail 1: orphan vector header not #include'd in tests/.
            test_c.unlink()
            orphan_errs = check_formal_coverage(
                repo, fsrc, fbuild, lean_cov_p, needs_p, meta_p
            )
            self.assertTrue(any("orphan" in e for e in orphan_errs))
            test_c.write_text(
                '#include "kernel/arch/arm64/demo_vectors.h"\n',
                encoding="utf-8",
            )

            # Hard fail 2: unknown -- manifest:: row in Canonical/.
            (canon_dir / "Demo.lean").write_text(
                "-- manifest:: UNKNOWN_ROW\ndef bad : Nat := 1\n",
                encoding="utf-8",
            )
            bad_m_errs = check_formal_coverage(
                repo, fsrc, fbuild, lean_cov_p, needs_p, meta_p
            )
            self.assertTrue(any("UNKNOWN_ROW" in e for e in bad_m_errs))
            (canon_dir / "Demo.lean").write_text(
                "-- manifest:: ROW_A\ndef rowA : Nat := 0x10\n"
                "-- manifest:: XBD:sys/mman.h\ndef mmanFlag : Nat := 1\n",
                encoding="utf-8",
            )

            # Hard fail 3: lifted module with zero IRProof theorems.
            bad_cov = dict(lean_cov)
            bad_cov["ir_proof_theorems"] = []
            lean_cov_p.write_text(json.dumps(bad_cov), encoding="utf-8")
            no_ir_errs = check_formal_coverage(
                repo, fsrc, fbuild, lean_cov_p, needs_p, meta_p
            )
            self.assertTrue(any("zero theorems" in e for e in no_ir_errs))

            # Hard fail 4: subset violation in coverage-lean.json.
            bad_sub = dict(lean_cov)
            bad_sub["proved_canonical_predicates"] = ["Canonical.GHOST"]
            lean_cov_p.write_text(json.dumps(bad_sub), encoding="utf-8")
            sub_errs = check_formal_coverage(
                repo, fsrc, fbuild, lean_cov_p, needs_p, meta_p
            )
            self.assertTrue(any("not subset" in e for e in sub_errs))

            # Hard fail 5: missing required field in coverage-lean.json.
            missing_fld = dict(lean_cov)
            del missing_fld["proof_theorems"]
            lean_cov_p.write_text(json.dumps(missing_fld), encoding="utf-8")
            fld_errs = check_formal_coverage(
                repo, fsrc, fbuild, lean_cov_p, needs_p, meta_p
            )
            self.assertTrue(any("proof_theorems" in e for e in fld_errs))
            lean_cov_p.write_text(json.dumps(lean_cov), encoding="utf-8")

            # Hard fail 6: missing JSON input file.
            miss_errs = check_formal_coverage(
                repo, fsrc, fbuild, fbuild / "absent.json", needs_p, meta_p
            )
            self.assertTrue(any("missing" in e for e in miss_errs))

            # Hard fail 7: malformed -- manifest:: annotation in Canonical/.
            (canon_dir / "Demo.lean").write_text(
                "-- manifest:: BAD-ROW\ndef x : Nat := 1\n",
                encoding="utf-8",
            )
            mal_errs = check_formal_coverage(
                repo, fsrc, fbuild, lean_cov_p, needs_p, meta_p
            )
            self.assertTrue(any("malformed" in e for e in mal_errs))
            (canon_dir / "Demo.lean").write_text(
                "-- manifest:: ROW_A\ndef rowA : Nat := 0x10\n"
                "-- manifest:: XBD:sys/mman.h\ndef mmanFlag : Nat := 1\n",
                encoding="utf-8",
            )

            # Hard fail 8: missing registered LLVM lift C source.
            bad_meta_src = {
                "llvm_lifts": [
                    {
                        "name": "gone",
                        "source": "kernel/arch/arm64/gone.c",
                        "lean_module": "Extracted.Kernel.Arch.Arm64.Gone",
                    }
                ],
                "vector_exports": meta["vector_exports"],
            }
            meta_p.write_text(json.dumps(bad_meta_src), encoding="utf-8")
            src_errs = check_formal_coverage(
                repo, fsrc, fbuild, lean_cov_p, needs_p, meta_p
            )
            self.assertTrue(any("source missing" in e for e in src_errs))
            meta_p.write_text(json.dumps(meta), encoding="utf-8")

            # Hard fail 9: lifted module exporting zero Extracted.* functions.
            zero_ext = dict(lean_cov)
            zero_ext["extracted_functions"] = []
            zero_ext["ir_proved_extracted_functions"] = []
            lean_cov_p.write_text(json.dumps(zero_ext), encoding="utf-8")
            zext_errs = check_formal_coverage(
                repo, fsrc, fbuild, lean_cov_p, needs_p, meta_p
            )
            self.assertTrue(any("zero functions" in e for e in zext_errs))
            lean_cov_p.write_text(json.dumps(lean_cov), encoding="utf-8")

            # Hard fail 10: missing exported vector header file on disk.
            hdr.unlink()
            mhdr_errs = check_formal_coverage(
                repo, fsrc, fbuild, lean_cov_p, needs_p, meta_p
            )
            self.assertTrue(
                any("missing exported vector header" in e for e in mhdr_errs)
            )
            hdr.write_text("#define DEMO_VECTOR_COUNT 4u\n", encoding="utf-8")

            # Hard fail 11: missing repository manifest TSV file.
            usb_tsv.unlink()
            mtsv_errs = check_formal_coverage(
                repo, fsrc, fbuild, lean_cov_p, needs_p, meta_p
            )
            self.assertTrue(any("missing manifest TSV" in e for e in mtsv_errs))
            usb_tsv.write_text(
                "USB20\tCh9\tUSB_R1\treg\tUSB_CH9\t0x1\thttp://x\n",
                encoding="utf-8",
            )

            # Hard fail 12: overlap between proved and assumed predicates.
            bad_ov = dict(lean_cov)
            bad_ov["assumed_canonical_predicates"] = ["Canonical.P1"]
            lean_cov_p.write_text(json.dumps(bad_ov), encoding="utf-8")
            ov_errs = check_formal_coverage(
                repo, fsrc, fbuild, lean_cov_p, needs_p, meta_p
            )
            self.assertTrue(any("overlaps" in e for e in ov_errs))

        # Verify live Lean Environment export distinguishes proved conclusions
        # from hypothesis-only hardware preconditions.
        real_lean_cov = ROOT / "build" / "formal" / "coverage-lean.json"
        if real_lean_cov.is_file():
            live = json.loads(real_lean_cov.read_text(encoding="utf-8"))
            self.assertIn(
                "Canonical.BCM2711.PMWatchdog.hasValidPassword",
                live["proved_canonical_predicates"],
            )
            self.assertNotIn(
                "Canonical.BCM2711.PMWatchdog.validRstcReadback",
                live["proved_canonical_predicates"],
            )
            self.assertIn(
                "Canonical.BCM2711.PMWatchdog.validRstcReadback",
                live["assumed_canonical_predicates"],
            )


if __name__ == "__main__":
    unittest.main()
