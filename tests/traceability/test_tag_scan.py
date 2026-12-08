##
# @file     test_tag_scan.py
# @brief    Unit tests for tag_scan.py in-code need:: tag extraction
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Unit tests for `config/sphinx/tag_scan.py`."""

# need:: VER_DOCS_0003 VER_DOCS_0010

from __future__ import annotations

import importlib.util
import os
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "config" / "sphinx"))

from need_tag_check import find_untagged_active_needs  # noqa: E402
from needs_model import (  # noqa: E402
    CODE_ALLOWED_PREFIXES,
    CODE_FORBIDDEN_PREFIXES,
    VER_METHOD_TAGS,
    get_comment_markers,
)
from readme_include import rewrite_readme_for_docs  # noqa: E402
from tag_scan import extract_tags_from_line, scan_repository  # noqa: E402


class TagScanTests(unittest.TestCase):
    """Tests for comment-marker-anchored `need::` extraction."""

    def test_extracts_valid_comment_tags(self) -> None:
        self.assertEqual(
            extract_tags_from_line("# need:: COMP_IPC_0001", ("#",)),
            ("COMP_IPC_0001",),
        )
        self.assertEqual(
            extract_tags_from_line(
                "  /* need:: ARC_IPC_0001 ICD_IPC_0001 */",
                ("//", "/*"),
            ),
            ("ARC_IPC_0001", "ICD_IPC_0001"),
        )
        self.assertEqual(
            extract_tags_from_line(
                "/** \\req{COMP_IPC_0001} */",
                ("//", "/*"),
            ),
            ("COMP_IPC_0001",),
        )
        self.assertEqual(
            extract_tags_from_line("-- need:: SWR_BOOT_0007", ("--",)),
            ("SWR_BOOT_0007",),
        )
        self.assertEqual(
            extract_tags_from_line("# need::", ("#",)),
            (),
        )

    def test_ignores_prose_mentions_of_need_syntax(self) -> None:
        self.assertIsNone(
            extract_tags_from_line(
                "# Use need:: COMP_IPC_0001 for links", ("#",)
            )
        )
        self.assertIsNone(
            extract_tags_from_line('text = "need:: COMP_IPC_0001"', ("#",))
        )

    def test_scan_repository_detects_test_files_and_tags(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "src").mkdir()
            (root / "tests").mkdir()
            (root / "src" / "mod.py").write_text(
                "# need:: COMP_IPC_0001\nx = 1\n", encoding="utf-8"
            )
            (root / "tests" / "test_mod.py").write_text(
                "# need:: VER_IPC_0001\n", encoding="utf-8"
            )
            result = scan_repository(root)
            self.assertEqual(len(result.tags), 2)
            self.assertEqual(result.test_files, ("tests/test_mod.py",))

    def test_bidirectional_coverage_flags_untagged_active_items(self) -> None:
        needs = {
            "ICD_IPC_0001": {"type": "icd", "status": "active", "tags": []},
            "COMP_IPC_0001": {"type": "comp", "status": "active", "tags": []},
            "COMP_IPC_0002": {"type": "comp", "status": "draft", "tags": []},
            "VER_IPC_0001": {
                "type": "ver",
                "status": "active",
                "tags": ["unit"],
            },
            "VER_IPC_0002": {
                "type": "ver",
                "status": "active",
                "tags": ["analysis"],
            },
        }
        missing = find_untagged_active_needs(needs, {"ICD_IPC_0001"})
        ids = [need_id for need_id, _ in missing]
        self.assertEqual(ids, ["COMP_IPC_0001", "VER_IPC_0001"])

    def test_scan_repository_flags_transient_planning_ids_in_code(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "src").mkdir()
            (root / "src" / "mod.c").write_text(
                "/* need:: COMP_IPC_0001 */\n"
                "/* TSK_0007 and RDM_0003 should be flagged */\n",
                encoding="utf-8",
            )
            result = scan_repository(root)
            self.assertEqual(
                result.planning_refs,
                (
                    ("src/mod.c", 2, "TSK_0007"),
                    ("src/mod.c", 2, "RDM_0003"),
                ),
            )


    def test_rewrite_readme_links_for_sphinx_index(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "docs" / "records").mkdir(parents=True)
            (root / "docs" / "skills" / "cmake").mkdir(parents=True)
            (root / "docs" / "index.md").write_text(
                "# Index\n", encoding="utf-8"
            )
            (root / "docs" / "records" / "TASKS.md").write_text(
                "# Tasks\n", encoding="utf-8"
            )
            (root / "docs" / "skills" / "cmake" / "SKILL.md").write_text(
                "# Skill\n", encoding="utf-8"
            )
            (root / "AGENTS.md").write_text("# Agents\n", encoding="utf-8")

            src = (
                "See [TASKS](docs/records/TASKS.md), "
                "[index](docs/index.md), "
                "[AGENTS.md](AGENTS.md), and "
                "[cmake\nskill](docs/skills/cmake/SKILL.md).\n\n"
                "```mermaid\n"
                "flowchart TD\n"
                '    A["[keep](docs/records/TASKS.md)"]\n'
                "```\n"
            )
            rewritten = rewrite_readme_for_docs(
                src,
                repo_root=root,
                docs_dir=root / "docs",
                exclude_patterns=["README.md", "skills"],
                repo_url="",
            )
            self.assertIn("[TASKS](records/TASKS.md)", rewritten)
            self.assertIn("[index](#traceability-documents)", rewritten)
            self.assertIn("`AGENTS.md`", rewritten)
            self.assertIn("(`docs/skills/cmake/SKILL.md`)", rewritten)
            self.assertIn('A["[keep](docs/records/TASKS.md)"]', rewritten)

    def test_lean_markers_swr_in_code_and_proof_files(self) -> None:
        self.assertEqual(get_comment_markers("formal/Specs/Foo.lean"), ("--",))
        self.assertIn("SWR", CODE_ALLOWED_PREFIXES)
        self.assertNotIn("SWR", CODE_FORBIDDEN_PREFIXES)
        self.assertIn("SYS", CODE_FORBIDDEN_PREFIXES)
        self.assertIn("formal", VER_METHOD_TAGS)

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "formal" / "Models").mkdir(parents=True)
            (root / "formal" / "Proofs").mkdir(parents=True)
            (root / "formal" / "Models" / "Watchdog.lean").write_text(
                "-- need:: COMP_BOOT_0011 SWR_BOOT_0007\ndef x := 1\n",
                encoding="utf-8",
            )
            (root / "formal" / "Proofs" / "WatchdogProof.lean").write_text(
                "-- need:: VER_BOOT_0013\ntheorem ok : True := trivial\n",
                encoding="utf-8",
            )
            result = scan_repository(root)
            self.assertEqual(len(result.tags), 2)
            self.assertEqual(
                result.test_files, ("formal/Proofs/WatchdogProof.lean",)
            )

    def test_check_formal_helpers_are_falsifiable(self) -> None:
        formal_tools = ROOT / "formal" / "Tools"
        if str(formal_tools) not in sys.path:
            sys.path.insert(0, str(formal_tools))
        from check_formal import (  # noqa: PLC0415
            check_needs_json,
            check_no_sorry,
            check_source_clean,
        )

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
            self.assertEqual(len(check_source_clean(root)), 1)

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

    def test_conf_loads_external_formal_needs_and_builder_filter(self) -> None:
        formal_tools = ROOT / "formal" / "Tools"
        if str(formal_tools) not in sys.path:
            sys.path.insert(0, str(formal_tools))
        from check_formal import check_needs_json  # noqa: PLC0415

        with tempfile.TemporaryDirectory() as tmp:
            ext_json = Path(tmp) / "needs.json"
            ext_json.write_text(
                '{"created":"2026-01-01T00:00:00Z","current_version":"1.0",'
                '"project":"microkernel","versions":{"1.0":{'
                '"created":"2026-01-01T00:00:00Z","needs_amount":1,'
                '"needs":{"SWR_BOOT_9999":{"id":"SWR_BOOT_9999","type":"swr",'
                '"title":"Sample","content":"Body","status":"draft",'
                '"derives":["SWR_BOOT_0007"],"traces":["WDR_0017"],'
                '"tags":[],"posix":"","docname":"formal/Specs/Trace.lean"}}}}}',
                encoding="utf-8",
            )
            self.assertEqual(check_needs_json(ext_json), [])

            old_env = os.environ.get("MICROKERNEL_FORMAL_NEEDS_JSON")
            os.environ["MICROKERNEL_FORMAL_NEEDS_JSON"] = str(ext_json)
            try:
                spec = importlib.util.spec_from_file_location(
                    "microkernel_sphinx_conf_test",
                    ROOT / "config" / "sphinx" / "conf.py",
                )
                assert spec is not None and spec.loader is not None
                mod = importlib.util.module_from_spec(spec)
                spec.loader.exec_module(mod)
                self.assertEqual(mod.needs_builder_filter, "")
                self.assertEqual(len(mod.needs_external_needs), 1)
                entry = mod.needs_external_needs[0]
                self.assertEqual(entry["json_path"], str(ext_json))
                self.assertEqual(entry["version"], "1.0")
            finally:
                if old_env is None:
                    os.environ.pop("MICROKERNEL_FORMAL_NEEDS_JSON", None)
                else:
                    os.environ["MICROKERNEL_FORMAL_NEEDS_JSON"] = old_env

    def test_manifest_audit_detects_constant_drift(self) -> None:
        formal_tools = ROOT / "formal" / "Tools"
        if str(formal_tools) not in sys.path:
            sys.path.insert(0, str(formal_tools))
        from check_formal import check_manifest_audit  # noqa: PLC0415

        manifest = (
            ROOT
            / "docs"
            / "skills"
            / "arm64-bcm2711-hw"
            / "references"
            / "arm64-bcm2711-manifest.tsv"
        )
        self.assertEqual(check_manifest_audit(ROOT / "formal", manifest), [])

        with tempfile.TemporaryDirectory() as tmp:
            fake_formal = Path(tmp)
            spec_dir = fake_formal / "Specs" / "Bcm2711"
            spec_dir.mkdir(parents=True)
            orig = (
                ROOT / "formal" / "Specs" / "Bcm2711" / "PmWatchdog.lean"
            ).read_text(encoding="utf-8")
            drifted = orig.replace("0x5A000000#32", "0x5B000000#32").replace(
                "0x000FFFFF#32", "0x0007FFFF#32"
            ).replace(
                "def pmRstcAddr : BitVec 64 := pmBase + pmRstcOffset",
                "def pmRstcAddr : BitVec 64 := 0xDEADBEEF#64",
            )
            (spec_dir / "PmWatchdog.lean").write_text(drifted, encoding="utf-8")
            errors = check_manifest_audit(fake_formal, manifest)
            self.assertEqual(len(errors), 3)

    def test_lifter_fail_closed_check_is_falsifiable(self) -> None:
        formal_tools = ROOT / "formal" / "Tools"
        if str(formal_tools) not in sys.path:
            sys.path.insert(0, str(formal_tools))
        from check_formal import check_lifter_fail_closed  # noqa: PLC0415

        with tempfile.TemporaryDirectory() as tmp:
            fake_ok = Path(tmp) / "fake_lifter.sh"
            fake_ok.write_text("#!/bin/sh\nexit 0\n", encoding="utf-8")
            fake_ok.chmod(0o755)
            errors = check_lifter_fail_closed(fake_ok)
            self.assertTrue(len(errors) >= 19)

            fake_leak = Path(tmp) / "fake_leak.sh"
            fake_leak.write_text(
                '#!/bin/sh\ntouch "$4"\nexit 1\n', encoding="utf-8"
            )
            fake_leak.chmod(0o755)
            leak_errors = check_lifter_fail_closed(fake_leak)
            self.assertTrue(len(leak_errors) >= 19)
            self.assertTrue(any("wrote output file" in e for e in leak_errors))

        real_lifter = ROOT / "build" / "formal" / "llvm-lifter"
        if real_lifter.is_file():
            self.assertEqual(check_lifter_fail_closed(real_lifter), [])


if __name__ == "__main__":
    unittest.main()
