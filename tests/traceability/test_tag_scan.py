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
import readme_include  # noqa: E402
from readme_include import (  # noqa: E402
    MermaidDirective,
    _inject_layout_css,
    _inject_mermaid_css,
    rewrite_readme_for_docs,
)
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
        self.assertEqual(
            get_comment_markers("formal/Canonical/Foo.lean"), ("--",)
        )
        self.assertIn("SWR", CODE_ALLOWED_PREFIXES)
        self.assertNotIn("SWR", CODE_FORBIDDEN_PREFIXES)
        self.assertIn("SYS", CODE_FORBIDDEN_PREFIXES)
        self.assertIn("formal", VER_METHOD_TAGS)

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            arm64 = root / "formal" / "Design" / "Kernel" / "Arch" / "Arm64"
            arm64.mkdir(parents=True)
            (arm64 / "WatchdogModel.lean").write_text(
                "-- need:: COMP_BOOT_0011 SWR_BOOT_0007\ndef x := 1\n",
                encoding="utf-8",
            )
            (arm64 / "WatchdogProof.lean").write_text(
                "-- need:: VER_BOOT_0013\ntheorem ok : True := trivial\n",
                encoding="utf-8",
            )
            (arm64 / "WatchdogIRProof.lean").write_text(
                "-- need:: VER_BOOT_0015\ntheorem ir_ok : True := trivial\n",
                encoding="utf-8",
            )
            result = scan_repository(root)
            self.assertEqual(len(result.tags), 3)
            self.assertEqual(
                result.test_files,
                (
                    "formal/Design/Kernel/Arch/Arm64/WatchdogIRProof.lean",
                    "formal/Design/Kernel/Arch/Arm64/WatchdogProof.lean",
                ),
            )

    def test_conf_loads_external_formal_needs_and_builder_filter(self) -> None:
        formal_tools = ROOT / "tools" / "formal"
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
                '"tags":[],"posix":"",'
                '"docname":"formal/Common/Trace.lean"}}}}}',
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

    def test_mermaid_directive_and_css_injection(self) -> None:
        directive = object.__new__(MermaidDirective)
        directive.content = [
            "flowchart TD",
            '    A["Line 1<br/>Line 2"] --> B["Target"]',
        ]
        result = directive.run()
        self.assertEqual(len(result), 1)
        html_out = result[0].astext()
        self.assertTrue(html_out.startswith('<div class="mermaid">\n'))
        self.assertTrue(html_out.endswith("\n</div>\n"))
        self.assertNotIn("<pre", html_out)
        self.assertNotIn("&quot;", html_out)
        self.assertIn('A["Line 1&lt;br/&gt;Line 2"]', html_out)
        self.assertIn("--&gt;", html_out)

        ctx_layout_none: dict[str, object] = {
            "body": "<p>No diagram here</p>",
            "metatags": None,
        }
        _inject_layout_css(
            None, "page", "page.html", ctx_layout_none, None  # type: ignore
        )
        layout_none = str(ctx_layout_none["metatags"])
        self.assertTrue(layout_none.startswith("<style>\n"))
        self.assertIn("body > div.document", layout_none)
        self.assertIn("body > div.footer", layout_none)
        self.assertIn("body > div.document div.body", layout_none)
        self.assertIn("max-width: none;", layout_none)

        ctx_layout: dict[str, object] = {
            "body": "<p>No diagram here</p>",
            "metatags": "<meta/>",
        }
        _inject_layout_css(
            None, "page", "page.html", ctx_layout, None  # type: ignore
        )
        layout_css = str(ctx_layout["metatags"])
        self.assertTrue(layout_css.startswith("<meta/><style>\n"))
        self.assertIn("@media screen and (min-width: 941px)", layout_css)
        self.assertIn("width: min(1280px, calc(100% - 40px))", layout_css)

        ctx_none: dict[str, object] = {
            "body": f"<p>Intro</p>{html_out}",
            "metatags": None,
        }
        _inject_mermaid_css(
            None, "page", "page.html", ctx_none, None  # type: ignore
        )
        css_none = str(ctx_none["metatags"])
        self.assertTrue(css_none.startswith("<style>\n"))
        self.assertIn('div.mermaid:not([data-processed="true"])', css_none)
        self.assertIn('div.mermaid[data-processed="true"]', css_none)
        self.assertIn("div.body div.mermaid svg p", css_none)
        self.assertIn(".mermaid-lightbox-box svg p", css_none)
        self.assertIn(".mermaid-lightbox-close", css_none)
        self.assertIn("box-sizing: border-box;", css_none)
        self.assertIn("max-width: none;", css_none)

        ctx_existing: dict[str, object] = {
            "body": html_out,
            "metatags": "<meta name='x'/>",
        }
        _inject_mermaid_css(
            None, "page", "page.html", ctx_existing, None  # type: ignore
        )
        css_existing = str(ctx_existing["metatags"])
        self.assertTrue(css_existing.startswith("<meta name='x'/><style>\n"))

        ctx_plain: dict[str, object] = {
            "body": "<p>No diagram here</p>",
            "metatags": "<meta/>",
        }
        _inject_mermaid_css(
            None, "page", "page.html", ctx_plain, None  # type: ignore
        )
        self.assertEqual(ctx_plain["metatags"], "<meta/>")

        directives: dict[str, object] = {}
        hooks: list[tuple[str, object]] = []
        js_files: list[tuple[object, dict[str, object]]] = []

        class _FakeApp:
            def add_directive(self, name: str, cls: object) -> None:
                directives[name] = cls

            def connect(self, event: str, callback: object) -> None:
                hooks.append((event, callback))

            def add_js_file(self, filename: object, **kwargs: object) -> None:
                js_files.append((filename, kwargs))

        readme_include.setup(_FakeApp())  # type: ignore[arg-type]
        self.assertIs(directives.get("mermaid"), MermaidDirective)
        self.assertIn(("html-page-context", _inject_layout_css), hooks)
        self.assertIn(("html-page-context", _inject_mermaid_css), hooks)
        self.assertTrue(len(js_files) >= 2)
        init_body = str(js_files[-1][1].get("body", ""))
        self.assertIn("nodeSpacing", init_body)
        self.assertIn("mermaid-lightbox", init_body)
        self.assertIn("Escape", init_body)
        self.assertIn("closest('a')", init_body)
        self.assertIn("viewBox", init_body)
        self.assertIn("aria-modal", init_body)
        self.assertIn("'role', 'dialog'", init_body)
        self.assertIn("prevFocus", init_body)
        self.assertIn("namespaceSvgIds", init_body)


if __name__ == "__main__":
    unittest.main()
