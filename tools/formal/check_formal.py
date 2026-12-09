##
# @file     check_formal.py
# @brief    CTest checks for formal/ needs.json, zero-sorry, audits, clean tree
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Checks run by `formal/CMakeLists.txt` CTest targets."""

# need:: VER_DOCS_0010 VER_DOCS_0011

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
import tempfile
from collections.abc import Sequence
from pathlib import Path

FORBIDDEN_RE = re.compile(r"\b(sorry|admit)\b")
SWR_DECL_RE = re.compile(r'\bid\s*:=\s*"(SWR_[A-Z0-9_]+)"')
MANIFEST_PREFIX_RE = re.compile(r"^\s*--\s*manifest::")
MANIFEST_TAG_RE = re.compile(
    r"^\s*--\s*manifest::\s*([A-Za-z0-9_]+)(?:\s+([A-Za-z0-9_]+))?\s*$"
)
DEF_NAME_RE = re.compile(r"^\s*def\s+([A-Za-z0-9_]+)\b")


def _strip_lean_comments(text: str, *, strip_strings: bool = True) -> str:
    """Replace Lean comments (and optionally strings) with spaces."""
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
                if strip_strings:
                    out.append("\n" if nxt == "\n" else "  ")
                else:
                    out.append(ch + nxt)
                i += 2
            elif ch == '"':
                in_string = False
                out.append(" " if strip_strings else ch)
                i += 1
            elif ch == "\n":
                out.append("\n")
                i += 1
            else:
                out.append(" " if strip_strings else ch)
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
            out.append(" " if strip_strings else ch)
            i += 1
        else:
            out.append(ch)
            i += 1

    return "".join(out)


def _strip_lean_comments_and_strings(text: str) -> str:
    """Replace Lean comments and string bodies with spaces, keeping lines."""
    return _strip_lean_comments(text, strip_strings=True)


def check_needs_json(
    path: Path,
    specs_root: Path | None = None,
    specs_roots: Sequence[Path] | None = None,
) -> list[str]:
    """Validate Sphinx-Needs 9 schema and `SWR_` export completeness."""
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

    roots: list[Path] = []
    if specs_root is not None:
        roots.append(specs_root)
    if specs_roots is not None:
        roots.extend(specs_roots)

    for root in roots:
        if not root.is_dir():
            errors.append(f"missing specs root directory: {root}")
            continue
        for lean_file in sorted(root.rglob("*.lean")):
            rel = lean_file.relative_to(root).as_posix()
            no_comments = _strip_lean_comments(
                lean_file.read_text(encoding="utf-8"), strip_strings=False
            )
            for match in SWR_DECL_RE.finditer(no_comments):
                swr_id = match.group(1)
                if swr_id not in needs:
                    errors.append(
                        f"{root.name}/{rel}: declared '{swr_id}' missing from "
                        f"{path.name} (wire into subtree allNeeds)"
                    )
    return errors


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
    """Fail if Lake caches, Python caches, or generated files entered tree."""
    errors: list[str] = []
    seen: set[Path] = set()
    for forbidden in (
        ".lake",
        "lake-manifest.json",
        "needs.json",
        "watchdog_vectors.h",
        "Extracted",
        "Extracted.lean",
        "watchdog.ll",
        "llvm-lifter",
        "llvm-lean",
    ):
        cand = src_root / forbidden
        if cand.exists():
            seen.add(cand)
            errors.append(
                f"build artifact must not exist in source tree: "
                f"formal/{forbidden}"
            )
    for pattern in (".lake", "__pycache__", "*.ll", "*_vectors.h", "*.olean"):
        for match in sorted(src_root.rglob(pattern)):
            if match in seen:
                continue
            seen.add(match)
            rel = match.relative_to(src_root).as_posix()
            errors.append(
                f"build artifact must not exist in source tree: formal/{rel}"
            )
    return errors


def _parse_lean_int_defs(lean_path: Path) -> dict[str, int]:
    """Extract numeric `def <name> : ... := <expr>` constants from Lean."""
    defs: dict[str, int] = {}
    pat_lit = re.compile(
        r"^\s*def\s+([A-Za-z0-9_]+)\s*:\s*(?:BitVec\s+\d+|Nat)\s*:=\s*"
        r"(0x[0-9A-Fa-f]+|\d+)(?:#\d+)?\s*$"
    )
    pat_shl = re.compile(
        r"^\s*def\s+([A-Za-z0-9_]+)\s*:\s*BitVec\s+\d+\s*:=\s*"
        r"(0x[0-9A-Fa-f]+|\d+)(?:#\d+)?\s*<<<\s*(\d+)\s*$"
    )
    pat_add = re.compile(
        r"^\s*def\s+([A-Za-z0-9_]+)\s*:\s*BitVec\s+\d+\s*:=\s*"
        r"([A-Za-z0-9_]+)\s*\+\s*([A-Za-z0-9_]+)\s*$"
    )
    stripped = _strip_lean_comments_and_strings(
        lean_path.read_text(encoding="utf-8")
    )
    for line in stripped.splitlines():
        m = pat_lit.match(line)
        if m:
            defs[m.group(1)] = int(m.group(2), 0)
            continue
        m = pat_shl.match(line)
        if m:
            defs[m.group(1)] = int(m.group(2), 0) << int(m.group(3), 10)
            continue
        m = pat_add.match(line)
        if m and m.group(2) in defs and m.group(3) in defs:
            defs[m.group(1)] = defs[m.group(2)] + defs[m.group(3)]
    return defs


def _parse_manifest_tsv(tsv_path: Path) -> dict[str, str]:
    """Map identifier -> factual_value from a skill `.tsv` manifest."""
    rows: dict[str, str] = {}
    for line in tsv_path.read_text(encoding="utf-8").splitlines():
        if not line or line.startswith("#"):
            continue
        cols = line.split("\t")
        if len(cols) >= 6:
            rows[cols[2]] = cols[5]
    return rows


def _extract_manifest_value(
    factual_value: str, key: str | None
) -> int | None:
    """Extract an integer value from a TSV `factual_value` field."""
    parts = [p.strip() for p in factual_value.split(",") if p.strip()]
    if not parts:
        return None
    if key is None:
        try:
            return int(parts[0], 0)
        except ValueError:
            return None
    for part in parts:
        if "=" in part:
            k, v = part.split("=", 1)
            if k == key:
                try:
                    return int(v, 0)
                except ValueError:
                    return None
        m = re.match(
            rf"^(0x[0-9A-Fa-f]+|\d+)_{re.escape(key)}$", part
        )
        if m:
            return int(m.group(1), 0)
    return None


def _collect_manifest_bindings(
    lean_path: Path,
) -> tuple[list[tuple[int, str, str | None, str]], list[str]]:
    """Collect `(line_no, row_id, key, def_name)` from `-- manifest::`."""
    raw_lines = lean_path.read_text(encoding="utf-8").splitlines()
    code_lines = _strip_lean_comments_and_strings(
        "\n".join(raw_lines) + "\n"
    ).splitlines()
    bindings: list[tuple[int, str, str | None, str]] = []
    errors: list[str] = []
    n = len(raw_lines)
    i = 0
    while i < n:
        if not MANIFEST_PREFIX_RE.match(raw_lines[i]):
            i += 1
            continue
        tag_line = i + 1
        m = MANIFEST_TAG_RE.match(raw_lines[i])
        if not m:
            errors.append(
                f"{lean_path.name}:{tag_line}: malformed '-- manifest::' "
                f"annotation"
            )
            i += 1
            continue
        row_id = m.group(1)
        key = m.group(2)
        j = i + 1
        while j < n and not code_lines[j].strip():
            j += 1
        if j >= n:
            errors.append(
                f"{lean_path.name}:{tag_line}: '-- manifest::' not followed "
                f"by a Lean def"
            )
            i += 1
            continue
        dm = DEF_NAME_RE.match(code_lines[j])
        if not dm:
            errors.append(
                f"{lean_path.name}:{tag_line}: '-- manifest::' must precede "
                f"a numeric 'def'"
            )
            i += 1
            continue
        bindings.append((tag_line, row_id, key, dm.group(1)))
        i += 1
    return bindings, errors


def check_manifest_audit(spec_path: Path, manifest_tsv: Path) -> list[str]:
    """Verify `-- manifest::` constants in a Lean spec against a `.tsv`."""
    if not spec_path.is_file():
        return [f"missing Lean spec: {spec_path}"]
    if not manifest_tsv.is_file():
        return [f"missing manifest TSV: {manifest_tsv}"]

    defs = _parse_lean_int_defs(spec_path)
    rows = _parse_manifest_tsv(manifest_tsv)
    bindings, errors = _collect_manifest_bindings(spec_path)
    if not bindings and not errors:
        return [
            f"{spec_path.name}: contains no '-- manifest::' audit annotations"
        ]

    for tag_line, row_id, key, def_name in bindings:
        if def_name not in defs:
            errors.append(
                f"{spec_path.name}:{tag_line}: could not evaluate numeric "
                f"constant '{def_name}'"
            )
            continue
        if row_id not in rows:
            errors.append(
                f"{spec_path.name}:{tag_line}: manifest missing row '{row_id}'"
            )
            continue
        expected = _extract_manifest_value(rows[row_id], key)
        if expected is None:
            label = f"{row_id} {key}" if key else row_id
            errors.append(
                f"{spec_path.name}:{tag_line}: manifest value not found for "
                f"'{label}'"
            )
            continue
        actual = defs[def_name]
        if actual != expected:
            errors.append(
                f"{spec_path.name}:{tag_line}: {def_name} = {hex(actual)} "
                f"does not match manifest value {hex(expected)}"
            )
    return errors


def check_llvm_lean_fail_closed(llvm_lean_exe: Path) -> list[str]:
    """Verify `llvm-lean` exits non-zero on unsupported LLVM IR inputs."""
    if not llvm_lean_exe.is_file():
        return [f"missing llvm-lean executable: {llvm_lean_exe}"]
    bad_cases = {
        "float_arg": (
            "define void @f(float %x) {\n  ret void\n}\n"
        ),
        "non_volatile_store": (
            "define void @f(i32 %x) {\n"
            "  store i32 %x, i32* inttoptr (i64 4262461476 to i32*)\n"
            "  ret void\n}\n"
        ),
        "non_volatile_load": (
            "define void @f() {\n"
            "  %v = load i32, i32* inttoptr (i64 4262461468 to i32*)\n"
            "  ret void\n}\n"
        ),
        "unknown_inline_asm": (
            "define void @f() {\n"
            '  call void asm sideeffect "nop", "~{memory}"()\n'
            "  ret void\n}\n"
        ),
        "unknown_call": (
            "declare void @ext()\n"
            "define void @f() {\n"
            "  call void @ext()\n"
            "  ret void\n}\n"
        ),
        "unsupported_opcode": (
            "define void @f(i32 %a, i32 %b) {\n"
            "  %c = sdiv i32 %a, %b\n"
            "  store volatile i32 %c, i32* inttoptr (i64 4262461476 to i32*)\n"
            "  ret void\n}\n"
        ),
        "multi_block_non_wfi": (
            "define void @f(i1 %c) {\n"
            "  br i1 %c, label %a, label %b\n"
            "a:\n  ret void\n"
            "b:\n  ret void\n}\n"
        ),
        "empty_module": "; no functions\n",
        "variable_shift": (
            "define void @f(i32 %a, i32 %b) {\n"
            "  %c = shl i32 %a, %b\n"
            "  store volatile i32 %c, i32* inttoptr (i64 4262461476 to i32*),"
            " align 4\n"
            "  ret void\n}\n"
        ),
        "oob_shift": (
            "define void @f(i32 %a) {\n"
            "  %c = shl i32 %a, 32\n"
            "  store volatile i32 %c, i32* inttoptr (i64 4262461476 to i32*),"
            " align 4\n"
            "  ret void\n}\n"
        ),
        "poison_nsw": (
            "define void @f(i32 %a) {\n"
            "  %c = add nsw i32 %a, 1\n"
            "  store volatile i32 %c, i32* inttoptr (i64 4262461476 to i32*),"
            " align 4\n"
            "  ret void\n}\n"
        ),
        "i1_binary": (
            "define void @f(i1 %a, i1 %b) {\n"
            "  %c = and i1 %a, %b\n"
            "  ret void\n}\n"
        ),
        "i1_zext": (
            "define void @f(i1 %a) {\n"
            "  %c = zext i1 %a to i32\n"
            "  store volatile i32 %c, i32* inttoptr (i64 4262461476 to i32*),"
            " align 4\n"
            "  ret void\n}\n"
        ),
        "i1_icmp": (
            "define void @f(i1 %a, i1 %b) {\n"
            "  %c = icmp slt i1 %a, %b\n"
            "  ret void\n}\n"
        ),
        "atomic_volatile_store": (
            "define void @f(i32 %x) {\n"
            "  store atomic volatile i32 %x,"
            " i32* inttoptr (i64 4262461476 to i32*) release, align 4\n"
            "  ret void\n}\n"
        ),
        "unaligned_volatile_store": (
            "define void @f(i32 %x) {\n"
            "  store volatile i32 %x, i32* inttoptr (i64 4262461476 to i32*),"
            " align 1\n"
            "  ret void\n}\n"
        ),
        "bad_inttoptr": (
            "define void @f(i32 %a) {\n"
            "  %p = inttoptr i32 %a to i32*\n"
            "  ret void\n}\n"
        ),
        "module_inline_asm": (
            'module asm "nop"\n'
            "define void @f() {\n  ret void\n}\n"
        ),
        "module_global": (
            "@g = global i32 0\n"
            "define void @f() {\n  ret void\n}\n"
        ),
    }
    errors: list[str] = []
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        for name, ir_text in bad_cases.items():
            ll_path = root / f"{name}.ll"
            out_path = root / f"{name}.lean"
            ll_path.write_text(ir_text, encoding="utf-8")
            proc = subprocess.run(
                [
                    str(llvm_lean_exe),
                    "--namespace",
                    "Extracted.Bad",
                    str(ll_path),
                    str(out_path),
                ],
                check=False,
                capture_output=True,
                text=True,
            )
            if proc.returncode == 0:
                errors.append(
                    f"llvm-lean unexpectedly accepted unsupported IR '{name}'"
                )
            if out_path.exists():
                errors.append(
                    f"llvm-lean wrote output file on rejected IR '{name}'"
                )
    return errors


def write_extracted_root(out_path: Path, modules: list[str]) -> list[str]:
    """Generate `build/formal/lake-ws/Extracted.lean` importing lifted mods."""
    lines = [
        "-- Generated by tools/formal/check_formal.py. Do not edit by hand.",
        "",
        *[f"import {mod}" for mod in modules],
        "",
    ]
    content = "\n".join(lines)
    if (
        not out_path.is_file()
        or out_path.read_text(encoding="utf-8") != content
    ):
        out_path.write_text(content, encoding="utf-8")
    return []


def main(argv: list[str] | None = None) -> int:
    """CLI entry point returning 0 on pass or 1 on failure."""
    parser = argparse.ArgumentParser(description="Verify formal/ outputs.")
    sub = parser.add_subparsers(dest="cmd", required=True)

    p_needs = sub.add_parser("needs")
    p_needs.add_argument("path", type=Path)
    p_needs.add_argument("--specs-root", type=Path, action="append", default=[])

    p_sorry = sub.add_parser("no-sorry")
    p_sorry.add_argument("src_root", type=Path)

    p_clean = sub.add_parser("source-clean")
    p_clean.add_argument("src_root", type=Path)

    p_audit = sub.add_parser("manifest-audit")
    p_audit.add_argument("spec_path", type=Path)
    p_audit.add_argument("manifest_tsv", type=Path)

    p_fail = sub.add_parser("llvm-lean-fail-closed")
    p_fail.add_argument("llvm_lean_exe", type=Path)

    p_root = sub.add_parser("write-extracted-root")
    p_root.add_argument("out_path", type=Path)
    p_root.add_argument("modules", nargs="+")

    args = parser.parse_args(argv)
    if args.cmd == "needs":
        errors = check_needs_json(args.path, specs_roots=args.specs_root)
    elif args.cmd == "no-sorry":
        errors = check_no_sorry(args.src_root)
    elif args.cmd == "manifest-audit":
        errors = check_manifest_audit(args.spec_path, args.manifest_tsv)
    elif args.cmd == "llvm-lean-fail-closed":
        errors = check_llvm_lean_fail_closed(args.llvm_lean_exe)
    elif args.cmd == "write-extracted-root":
        errors = write_extracted_root(args.out_path, args.modules)
    else:
        errors = check_source_clean(args.src_root)

    for err in errors:
        print(f"ERROR: {err}", file=sys.stderr)
    return 1 if errors else 0


if __name__ == "__main__":
    raise SystemExit(main())
