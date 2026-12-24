##
# @file     test_source_links.py
# @brief    Unit tests for Sphinx source-link rewriting and needs-links export
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Unit tests for `source_links.py` and `needs_links.py`."""

# need:: VER_DOCS_0012


from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "config" / "sphinx"))

from needs_links import build_needs_links  # noqa: E402
from source_links import (  # noqa: E402
    load_link_map,
    resolve_source_link,
    rewrite_doctree_source_links,
)

LINK_MAP = {
    "files": {
        "src/power/monitor.c": {
            "page": "monitor_8c.html",
            "source": "monitor_8c_source.html",
        }
    }
}


class SourceLinksTests(unittest.TestCase):
    """Tests for relative and external source-link resolution."""

    def test_relative_source_link_from_nested_page(self) -> None:
        uri = resolve_source_link(
            "src/power/monitor.c",
            12,
            LINK_MAP,
            relative_link_base="../doxygen/html",
            from_docname="60-verification/code-trace",
        )
        self.assertEqual(
            uri, "../../doxygen/html/monitor_8c_source.html#l00012"
        )

    def test_relative_source_link_from_root_page(self) -> None:
        uri = resolve_source_link(
            "src/power/monitor.c",
            None,
            LINK_MAP,
            relative_link_base="../doxygen/html",
            from_docname="index",
        )
        self.assertEqual(uri, "../doxygen/html/monitor_8c.html")

    def test_external_base_urls(self) -> None:
        uri = resolve_source_link(
            "src/power/monitor.c",
            7,
            LINK_MAP,
            relative_link_base="../doxygen/html",
            doxygen_external_base_url="https://docs.example.com/doxygen/",
        )
        self.assertEqual(
            uri,
            "https://docs.example.com/doxygen/"
            "monitor_8c_source.html#l00007",
        )
        uri = resolve_source_link(
            "src/power/monitor.c",
            7,
            LINK_MAP,
            relative_link_base="../doxygen/html",
            docs_external_base_url="https://docs.example.com/manual/",
        )
        self.assertEqual(
            uri,
            "https://docs.example.com/doxygen/html/"
            "monitor_8c_source.html#l00007",
        )

    def test_missing_file_returns_none(self) -> None:
        self.assertIsNone(
            resolve_source_link("src/other.c", 1, LINK_MAP)
        )

    def test_load_link_map_returns_files_mapping(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "links.json"
            path.write_text(json.dumps(LINK_MAP), encoding="utf-8")
            self.assertEqual(load_link_map(path), LINK_MAP["files"])

    def test_rewrite_doctree_replaces_source_links(self) -> None:
        from docutils import nodes

        doctree = nodes.document("", "")
        para = nodes.paragraph()
        ref = nodes.reference(
            "", "src/power/monitor.c:12", refuri="old", classes=["source-link"]
        )
        ref["source_file"] = "src/power/monitor.c"
        ref["source_line"] = 12
        literal = nodes.literal(text="src/power/monitor.c:3")
        literal["source_file"] = "src/power/monitor.c"
        literal["source_line"] = 3
        para += ref
        para += literal
        doctree += para
        count = rewrite_doctree_source_links(
            doctree,
            LINK_MAP,
            relative_link_base="../doxygen/html",
            from_docname="index",
        )
        self.assertEqual(count, 2)
        self.assertEqual(
            ref["refuri"], "../doxygen/html/monitor_8c_source.html#l00012"
        )
        self.assertIsInstance(para.children[1], nodes.reference)
        self.assertEqual(
            para.children[1]["refuri"],
            "../doxygen/html/monitor_8c_source.html#l00003",
        )


class NeedsLinksTests(unittest.TestCase):
    """Tests for stable needs-links.json export data."""

    def test_build_needs_links_sorted_and_prefixed(self) -> None:
        needs = {
            "SWR_POWER_MONITOR": {"docname": "20-system/power"},
            "SYS_POWER_SUPPLY": {"docname": "20-system/power"},
        }
        links = build_needs_links(
            needs,
            base_url="https://docs.example.com/manual/",
            uri_resolver=lambda docname: f"{docname}.html",
        )
        self.assertEqual(
            list(links.keys()), ["SWR_POWER_MONITOR", "SYS_POWER_SUPPLY"]
        )
        self.assertEqual(
            links["SYS_POWER_SUPPLY"],
            {
                "page_url": "https://docs.example.com/manual/20-system/"
                "power.html",
                "anchor": "SYS_POWER_SUPPLY",
            },
        )

    def test_build_needs_links_relative_without_base(self) -> None:
        links = build_needs_links(
            {"ADR_SPHINX_NEEDS": {"docname": "30-architecture/adr/x"}}
        )
        self.assertEqual(
            links["ADR_SPHINX_NEEDS"],
            {
                "page_url": "30-architecture/adr/x.html",
                "anchor": "ADR_SPHINX_NEEDS",
            },
        )


if __name__ == "__main__":
    unittest.main()
