##
# @file     check_formal.py
# @brief    CTest checks for formal/ needs.json, zero-sorry, and clean tree
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Checks run by `formal/CMakeLists.txt` CTest targets."""

# need:: VER_DOCS_0010

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

FORBIDDEN_RE = re.compile(r"\b(sorry|admit)\b")


def check_needs_json(path: Path) -> list[str]:
    """Validate Sphinx-Needs 9 schema of `build/formal/needs.json`."""
    errors: list[str] = []
    if not path.is_file():
        return [f"missing needs.json: {path}"]
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        return [f"invalid JSON in {path}: {exc}"]

    if data.get("project") != "microkernel":
        errors.append(f"unexpected project: {data.get('project')!r}")
    cur = data.get("current_version")
    versions = data.get("versions")
    if not isinstance(versions, dict) or cur not in versions:
        errors.append("missing current_version entry in versions")
        return errors
    ver_obj = versions[cur]
    needs = ver_obj.get("needs")
    if not isinstance(needs, dict):
        errors.append("versions[current_version].needs must be a JSON object")
        return errors
    amount = ver_obj.get("needs_amount")
    if not isinstance(amount, int) or amount != len(needs):
        errors.append(
            f"needs_amount ({amount!r}) does not match needs count "
            f"({len(needs)})"
        )
    return errors


def _strip_lean_comments_and_strings(text: str) -> str:
    """Replace Lean comments and string bodies with spaces, keeping lines."""
    out: list[str] = []
    i = 0
    n = len(text)
    block_depth = 0
    in_line_comment = False
    in_string = False

    while i < n:
        ch = text[i]
        nxt = text[i + 1] if i + 1 < n else ""

        if in_line_comment:
            if ch == "\n":
                in_line_comment = False
                out.append("\n")
            else:
                out.append(" ")
            i += 1
            continue

        if block_depth > 0:
            if ch == "/" and nxt == "-":
                block_depth += 1
                out.append("  ")
                i += 2
            elif ch == "-" and nxt == "/":
                block_depth -= 1
                out.append("  ")
                i += 2
            elif ch == "\n":
                out.append("\n")
                i += 1
            else:
                out.append(" ")
                i += 1
            continue

        if in_string:
            if ch == "\\" and i + 1 < n:
                out.append("\n" if nxt == "\n" else "  ")
                i += 2
            elif ch == '"':
                in_string = False
                out.append(" ")
                i += 1
            elif ch == "\n":
                out.append("\n")
                i += 1
            else:
                out.append(" ")
                i += 1
            continue

        if ch == "-" and nxt == "-":
            in_line_comment = True
            out.append("  ")
            i += 2
        elif ch == "/" and nxt == "-":
            block_depth = 1
            out.append("  ")
            i += 2
        elif ch == '"':
            in_string = True
            out.append(" ")
            i += 1
        else:
            out.append(ch)
            i += 1

    return "".join(out)


def check_no_sorry(src_root: Path) -> list[str]:
    """Fail if any tracked `.lean` file contains `sorry` or `admit`."""
    errors: list[str] = []
    for path in sorted(src_root.rglob("*.lean")):
        stripped = _strip_lean_comments_and_strings(
            path.read_text(encoding="utf-8")
        )
        for line_no, code in enumerate(stripped.splitlines(), start=1):
            m = FORBIDDEN_RE.search(code)
            if m:
                rel = path.relative_to(src_root).as_posix()
                errors.append(f"{rel}:{line_no}: forbidden '{m.group(1)}'")
    return errors


def check_source_clean(src_root: Path) -> list[str]:
    """Fail if Lake caches or generated files entered `formal/`."""
    errors: list[str] = []
    for forbidden in (".lake", "lake-manifest.json", "needs.json"):
        if (src_root / forbidden).exists():
            errors.append(
                f"build artifact must not exist in source tree: "
                f"formal/{forbidden}"
            )
    return errors


def main(argv: list[str] | None = None) -> int:
    """CLI entry point returning 0 on pass or 1 on failure."""
    parser = argparse.ArgumentParser(description="Verify formal/ outputs.")
    sub = parser.add_subparsers(dest="cmd", required=True)

    p_needs = sub.add_parser("needs")
    p_needs.add_argument("path", type=Path)

    p_sorry = sub.add_parser("no-sorry")
    p_sorry.add_argument("src_root", type=Path)

    p_clean = sub.add_parser("source-clean")
    p_clean.add_argument("src_root", type=Path)

    args = parser.parse_args(argv)
    if args.cmd == "needs":
        errors = check_needs_json(args.path)
    elif args.cmd == "no-sorry":
        errors = check_no_sorry(args.src_root)
    else:
        errors = check_source_clean(args.src_root)

    for err in errors:
        print(f"ERROR: {err}", file=sys.stderr)
    return 1 if errors else 0


if __name__ == "__main__":
    raise SystemExit(main())
