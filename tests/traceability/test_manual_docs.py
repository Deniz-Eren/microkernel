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
BIN_DIR = REPO_ROOT / "bin"
BIN_UTILS_DIR = BIN_DIR / "utils"

LOCALE_VARS = frozenset(
    {
        "LANG",
        "LC_ALL",
        "LC_COLLATE",
        "LC_CTYPE",
        "LC_MESSAGES",
        "LC_MONETARY",
        "LC_NUMERIC",
        "LC_TIME",
    }
)
ENV_IGNORE_TOKENS = frozenset(
    {
        "ASCII",
        "BASE",
        "EOF",
        "POSIX",
        "STDERR",
        "STDIN",
        "STDOUT",
        "UTC",
        "UTF",
        "XSI",
    }
)
ENV_NEGATION_RE = re.compile(
    r"\b(not\s+used|ignored|does\s+not\s+read|not\s+read|no\s+extra|"
    r"unused|no\s+special|without\s+reading)\b",
    re.IGNORECASE,
)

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

    @staticmethod
    def _utility_source(stem: str) -> str | None:
        if stem == "ldd":
            return (REPO_ROOT / "libc" / "ldso" / "ldso.c").read_text(
                encoding="utf-8"
            )
        single = BIN_UTILS_DIR / f"{stem}.c"
        if single.is_file():
            return single.read_text(encoding="utf-8")
        subdir = BIN_DIR / stem
        if subdir.is_dir():
            return "\n".join(
                c.read_text(encoding="utf-8")
                for c in sorted(subdir.glob("*.c"))
            )
        return None

    @staticmethod
    def _section_body(text: str, heading: str) -> str:
        match = re.search(
            rf"^## {re.escape(heading)}\s*$(.*?)(?=^## |\Z)",
            text,
            re.MULTILINE | re.DOTALL,
        )
        return match.group(1) if match else ""

    def test_utility_manual_matches_source(self) -> None:
        """Verify documented utility options and env vars exist in C source."""
        opt_mismatches: list[str] = []
        env_mismatches: list[str] = []

        for page in sorted(UTILITIES_DIR.glob("*.md")):
            if page.name == "index.md":
                continue
            src = self._utility_source(page.stem)
            if src is None:
                continue
            text = page.read_text(encoding="utf-8")

            env_body = self._section_body(text, "Environment")
            for line in env_body.splitlines():
                if ENV_NEGATION_RE.search(line):
                    continue
                for var in re.findall(r"`([A-Z][A-Z0-9_]{1,})`", line):
                    if var in ENV_IGNORE_TOKENS:
                        continue
                    backed = bool(
                        re.search(rf'"{re.escape(var)}(?:=[^"]*)?"', src)
                    )
                    if not backed and var in LOCALE_VARS and "setlocale" in src:
                        backed = True
                    if not backed and var == "NLSPATH" and "catopen" in src:
                        backed = True
                    if not backed and var == "PATH" and (
                        "execvp" in src or "execlp" in src
                    ):
                        backed = True
                    if not backed and var == "TZ" and (
                        "tzset" in src
                        or "localtime" in src
                        or "mktime" in src
                    ):
                        backed = True
                    if not backed:
                        env_mismatches.append(f"{page.stem}: {var}")

            opt_body = self._section_body(text, "Options")
            getopt_strs = re.findall(
                r'getopt(?:_long)?\s*\([^,]+,[^,]+,\s*"([^"]+)"', src
            )
            for line in opt_body.splitlines():
                if not line.lstrip().startswith("|"):
                    continue
                cols = line.split("|")
                col1 = cols[1] if len(cols) > 2 else ""
                for ch in re.findall(
                    r"`-([A-Za-z0-9])(?:\b|[^A-Za-z0-9-])", col1
                ):
                    in_getopt = any(ch in gs for gs in getopt_strs)
                    direct = (
                        f"'{ch}'" in src
                        or f'"-{ch}"' in src
                        or f'"-{ch}=' in src
                    )
                    if not in_getopt and not direct:
                        opt_mismatches.append(f"{page.stem}: -{ch}")

        self.assertEqual(
            env_mismatches,
            [],
            f"Manual Environment claims absent from source: {env_mismatches}",
        )
        self.assertEqual(
            opt_mismatches,
            [],
            f"Manual Option claims absent from source: {opt_mismatches}",
        )


if __name__ == "__main__":
    unittest.main()
