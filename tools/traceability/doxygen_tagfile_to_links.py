#!/usr/bin/env python3
##
# @file     doxygen_tagfile_to_links.py
# @brief    Convert a Doxygen XML tagfile into a stable source link map
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Convert a Doxygen XML tagfile into a stable JSON source link map."""

# need:: COMP_DOCS_0007

from __future__ import annotations

import argparse
import json
import posixpath
import sys
import xml.etree.ElementTree as ET
from pathlib import Path
from typing import Any

SCHEMA_VERSION = 1
SOURCE_PAGE_SUFFIX = "_source.html"


def normalize_source_path(raw: str) -> str:
    """Normalize a repository source path to a POSIX relative path."""
    path = raw.strip().replace("\\", "/")
    if not path:
        return ""
    while path.startswith("./"):
        path = path[2:]
    normalized = posixpath.normpath(path)
    return "" if normalized == "." else normalized


def _child_text(element: ET.Element, tag: str) -> str:
    child = element.find(tag)
    if child is None or child.text is None:
        return ""
    return child.text.strip()


def _source_page(filename: str) -> str:
    if filename.endswith(SOURCE_PAGE_SUFFIX):
        return filename
    if filename.endswith(".html"):
        return f"{filename[:-5]}{SOURCE_PAGE_SUFFIX}"
    return f"{filename}{SOURCE_PAGE_SUFFIX}"


def _file_candidates(name: str, path: str) -> list[str]:
    candidates: list[str] = []
    if name:
        candidates.append(normalize_source_path(name))
    if path and name:
        candidates.append(normalize_source_path(f"{path}/{name}"))
    elif path:
        candidates.append(normalize_source_path(path))
    seen: set[str] = set()
    ordered: list[str] = []
    for candidate in candidates:
        if candidate and candidate not in seen:
            seen.add(candidate)
            ordered.append(candidate)
    return ordered


def parse_tagfile(tagfile: Path) -> dict[str, Any]:
    """Parse a Doxygen XML tagfile and return a stable link map mapping."""
    try:
        root = ET.parse(tagfile).getroot()
    except ET.ParseError as exc:
        raise ValueError(f"invalid Doxygen tagfile: {exc}") from exc
    if root.tag != "tagfile":
        raise ValueError(f"expected <tagfile> root, found <{root.tag}>")

    files: dict[str, dict[str, Any]] = {}
    for compound in root.findall("compound"):
        if compound.get("kind") != "file":
            continue
        name = _child_text(compound, "name")
        path = _child_text(compound, "path")
        filename = _child_text(compound, "filename")
        if not filename:
            continue
        members: dict[str, str] = {}
        for member in compound.findall("member"):
            member_name = _child_text(member, "name")
            anchor_file = _child_text(member, "anchorfile") or filename
            anchor = _child_text(member, "anchor")
            if member_name and anchor:
                members[member_name] = f"{anchor_file}#{anchor}"
        entry: dict[str, Any] = {
            "page": filename,
            "source": _source_page(filename),
            "members": dict(sorted(members.items())),
        }
        for candidate in _file_candidates(name, path):
            files[candidate] = entry

    return {
        "schema_version": SCHEMA_VERSION,
        "files": dict(sorted(files.items())),
    }


def convert_tagfile(
    tagfile: Path, output: Path | None = None
) -> dict[str, Any]:
    """Parse `tagfile` and write stable JSON to `output` when given."""
    data = parse_tagfile(tagfile)
    text = json.dumps(data, indent=2, sort_keys=True) + "\n"
    if output is not None:
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text(text, encoding="utf-8")
    return data


def main(argv: list[str] | None = None) -> int:
    """CLI entry point returning 0 (success), 1 (findings), or 2 (error)."""
    parser = argparse.ArgumentParser(
        description="Convert a Doxygen XML tagfile to a JSON link map."
    )
    parser.add_argument(
        "--tagfile", required=True, help="Path to the Doxygen tagfile."
    )
    parser.add_argument(
        "--output", help="Path for the JSON link map (default: stdout)."
    )
    args = parser.parse_args(argv)
    tagfile = Path(args.tagfile)
    if not tagfile.is_file():
        print(f"error: tagfile not found: {tagfile}", file=sys.stderr)
        return 2
    try:
        output = Path(args.output) if args.output else None
        data = convert_tagfile(tagfile, output)
    except (OSError, ValueError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2
    if args.output is None:
        print(json.dumps(data, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
