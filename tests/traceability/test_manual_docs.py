##
# @file     test_manual_docs.py
# @brief    Unit tests for docs/manual/ hygiene and utility template structure
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Verify docs/manual/ structure, index links, and utility page headings."""

# need:: VER_DOCS_0009

from __future__ import annotations

import re
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
MANUAL_DIR = REPO_ROOT / "docs" / "manual"
UTILITIES_DIR = MANUAL_DIR / "utilities"
BUILTINS_DIR = UTILITIES_DIR / "builtins"

REQUIRED_HEADINGS = [
    "## Synopsis",
    "## Description",
    "## Options",
    "## Operands",
    "## Environment",
    "## Input and Output",
    "## Exit Status",
    "## Examples",
    "## See Also",
]

PLANNING_ID_RE = re.compile(r"\b(?:TSK|RDM)_\d{4}\b")


class ManualDocsTests(unittest.TestCase):
    """Verify exportable manual hygiene and utility template rules."""

    def test_no_planning_ids_in_manual(self) -> None:
        """Keep internal planning IDs out of docs/manual/."""
        offenders: list[str] = []
        for md_file in sorted(MANUAL_DIR.rglob("*.md")):
            text = md_file.read_text(encoding="utf-8")
            if PLANNING_ID_RE.search(text):
                offenders.append(str(md_file.relative_to(REPO_ROOT)))
        self.assertEqual(offenders, [], f"Planning IDs found in: {offenders}")

    def test_utility_and_builtin_page_template(self) -> None:
        """Verify every command page has the 9 required headings in order."""
        pages = [
            p
            for p in sorted(UTILITIES_DIR.glob("*.md"))
            if p.name != "index.md"
        ] + [
            p
            for p in sorted(BUILTINS_DIR.glob("*.md"))
            if p.name != "index.md"
        ]
        self.assertGreater(len(pages), 0)
        for page in pages:
            lines = page.read_text(encoding="utf-8").splitlines()
            headings = [
                line.strip() for line in lines if line.startswith("## ")
            ]
            self.assertEqual(
                headings,
                REQUIRED_HEADINGS,
                f"Heading mismatch in {page.relative_to(REPO_ROOT)}",
            )

    def test_utility_and_builtin_index_entries(self) -> None:
        """Verify every utility and built-in page appears in its index.md."""
        util_index = (UTILITIES_DIR / "index.md").read_text(encoding="utf-8")
        for page in sorted(UTILITIES_DIR.glob("*.md")):
            if page.name == "index.md":
                continue
            self.assertIn(
                f"({page.name})",
                util_index,
                f"Missing {page.name} link in utilities/index.md",
            )

        builtin_index = (BUILTINS_DIR / "index.md").read_text(encoding="utf-8")
        for page in sorted(BUILTINS_DIR.glob("*.md")):
            if page.name == "index.md":
                continue
            self.assertIn(
                f"({page.name})",
                builtin_index,
                f"Missing {page.name} link in utilities/builtins/index.md",
            )


if __name__ == "__main__":
    unittest.main()
