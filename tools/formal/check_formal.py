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
    r"^\s*--\s*manifest::\s*([A-Za-z0-9_:./]+)(?:\s+([A-Za-z0-9_]+))?\s*$"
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
        "coverage-lean.json",
        "formal-meta.json",
        "formal-coverage.txt",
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


_MANIFEST_SPECS: tuple[tuple[str, str, int | None, int, int], ...] = (
    (
        "arm64_bcm2711",
        "docs/skills/arm64-bcm2711-hw/references/arm64-bcm2711-manifest.tsv",
        None,
        2,
        4,
    ),
    (
        "usb",
        "docs/skills/usb-device-host/references/usb-manifest.tsv",
        None,
        2,
        4,
    ),
    (
        "posix_issue8",
        "tests/posix/issue8-manifest.tsv",
        0,
        1,
        3,
    ),
)

_DESIGN_SUFFIXES: tuple[tuple[str, str], ...] = (
    ("ExportVectors", "vectors"),
    ("IRProof", "ir_proof"),
    ("Proof", "proof"),
    ("Model", "model"),
    ("Spec", "spec"),
)

_LEAN_COV_REQUIRED_KEYS: tuple[str, ...] = (
    "canonical_predicates",
    "design_spec_predicates",
    "proved_canonical_predicates",
    "assumed_canonical_predicates",
    "proved_design_spec_predicates",
    "design_model_functions",
    "proof_referenced_model_functions",
    "extracted_functions",
    "ir_proved_extracted_functions",
    "ir_proved_model_functions",
    "proof_theorems",
    "ir_proof_theorems",
)

_VECTOR_COUNT_RE = re.compile(r"#define\s+[A-Z0-9_]+_VECTOR_COUNT\s+(\d+)u?")
_TRACE_COUNT_RE = re.compile(r"#define\s+[A-Z0-9_]+_LEAN_TRACE_COUNT\s+(\d+)u?")


def _yn(flag: bool) -> str:
    return "yes" if flag else "no"


def _parse_manifest_rows(
    tsv_path: Path, prefix_col: int | None, id_col: int, group_col: int
) -> dict[str, str]:
    """Map unique manifest row key -> group name from a `.tsv` manifest."""
    rows: dict[str, str] = {}
    if not tsv_path.is_file():
        return rows
    cols_needed = [id_col, group_col]
    if prefix_col is not None:
        cols_needed.append(prefix_col)
    need_cols = max(cols_needed) + 1
    for line in tsv_path.read_text(encoding="utf-8").splitlines():
        if not line or line.startswith("#"):
            continue
        cols = line.split("\t")
        if len(cols) >= need_cols:
            ident = cols[id_col].strip()
            key = (
                f"{cols[prefix_col].strip()}:{ident}"
                if prefix_col is not None
                else ident
            )
            rows[key] = cols[group_col].strip()
    return rows


def _norm_c_key(rel_posix: str) -> str:
    """Normalize a C or Lean relative path for case-insensitive matching."""
    no_ext = rel_posix.removesuffix(".c").removesuffix(".lean")
    return no_ext.lower().replace("_", "").replace("-", "")


def _scan_production_c_files(repo_root: Path) -> dict[str, list[str]]:
    """Return sorted relative POSIX paths of production `.c` files per tree."""
    trees: dict[str, list[str]] = {}
    for tree in ("kernel", "servers", "libc", "bin"):
        root = repo_root / tree
        found: list[str] = []
        if root.is_dir():
            for path in sorted(root.rglob("*.c")):
                found.append(path.relative_to(repo_root).as_posix())
        trees[tree] = found
    return trees


def _scan_design_modules(
    formal_src: Path, c_index: dict[str, str]
) -> dict[str, dict[str, object]]:
    """Map mirrored C path (or Lean key) -> discovered Design artifacts."""
    design_root = formal_src / "Design"
    modules: dict[str, dict[str, object]] = {}
    if not design_root.is_dir():
        return modules
    for lean_file in sorted(design_root.rglob("*.lean")):
        stem = lean_file.stem
        role: str | None = None
        base_stem = stem
        for suffix, role_name in _DESIGN_SUFFIXES:
            if stem.endswith(suffix) and len(stem) > len(suffix):
                role = role_name
                base_stem = stem[: -len(suffix)]
                break
        if role is None:
            continue
        rel_dir = lean_file.parent.relative_to(design_root).as_posix()
        lean_key = f"{rel_dir}/{base_stem}" if rel_dir != "." else base_stem
        c_rel = c_index.get(_norm_c_key(lean_key), f"{lean_key.lower()}.c")
        entry = modules.setdefault(
            c_rel,
            {
                "lean_prefix": "Design." + lean_key.replace("/", "."),
                "spec": False,
                "model": False,
                "proof": False,
                "ir_proof": False,
                "vectors": False,
            },
        )
        entry[role] = True
    return modules


def _find_vector_consumers(repo_root: Path, output_rel: str) -> list[str]:
    """Find test files under `tests/` that `#include` `output_rel`."""
    tests_root = repo_root / "tests"
    if not tests_root.is_dir():
        return []
    inc_re = re.compile(
        rf'^\s*#\s*include\s*[<"]{re.escape(output_rel)}[>"]',
        re.MULTILINE,
    )
    consumers: list[str] = []
    for path in sorted(tests_root.rglob("*")):
        if not path.is_file() or path.suffix not in {".c", ".h"}:
            continue
        if inc_re.search(path.read_text(encoding="utf-8", errors="ignore")):
            consumers.append(path.relative_to(repo_root).as_posix())
    return consumers


def _parse_llvm_cov_summary(
    summary_paths: list[Path], repo_root: Path
) -> dict[str, str]:
    """Extract `file_rel -> 'lines=... branches=...'` from llvm-cov summary."""
    cov_map: dict[str, str] = {}
    root_prefix = repo_root.resolve().as_posix().rstrip("/") + "/"
    for path in summary_paths:
        if not path.is_file():
            continue
        text = path.read_text(encoding="utf-8", errors="ignore")
        for line in text.splitlines():
            parts = line.split()
            if len(parts) < 10 or not parts[0].endswith(".c"):
                continue
            fname = parts[0]
            if fname.startswith("/workspace/"):
                fname = fname[len("/workspace/") :]
            elif fname.startswith(root_prefix):
                fname = fname[len(root_prefix) :]
            fname = fname.lstrip("./")
            line_cov = parts[9] if len(parts) >= 10 else "n/a"
            branch_cov = parts[12] if len(parts) >= 13 else "n/a"
            cov_map[fname] = f"lines={line_cov} branches={branch_cov}"
    return cov_map


def check_formal_coverage(
    repo_root: Path,
    formal_src: Path,
    formal_build: Path,
    lean_coverage_json: Path,
    needs_json: Path,
    meta_json: Path,
    report_path: Path | None = None,
    llvm_cov_summaries: list[Path] | None = None,
) -> list[str]:
    """Validate formal coverage invariants and write `formal-coverage.txt`."""
    errors: list[str] = []
    for label, p in (
        ("Lean coverage JSON", lean_coverage_json),
        ("needs JSON", needs_json),
        ("formal metadata JSON", meta_json),
    ):
        if not p.is_file():
            errors.append(f"missing {label}: {p}")
    if errors:
        return errors

    try:
        lean_cov = json.loads(lean_coverage_json.read_text(encoding="utf-8"))
        needs_data = json.loads(needs_json.read_text(encoding="utf-8"))
        meta = json.loads(meta_json.read_text(encoding="utf-8"))
    except json.JSONDecodeError as exc:
        return [f"invalid formal JSON artifact: {exc}"]

    for key in _LEAN_COV_REQUIRED_KEYS:
        if key not in lean_cov or not isinstance(lean_cov[key], list):
            errors.append(f"coverage-lean.json missing list field '{key}'")
    if errors:
        return errors

    for sub_k, sup_k in (
        ("proved_canonical_predicates", "canonical_predicates"),
        ("assumed_canonical_predicates", "canonical_predicates"),
        ("proved_design_spec_predicates", "design_spec_predicates"),
        ("proof_referenced_model_functions", "design_model_functions"),
        ("ir_proved_extracted_functions", "extracted_functions"),
        ("ir_proved_model_functions", "design_model_functions"),
    ):
        extra = set(lean_cov[sub_k]) - set(lean_cov[sup_k])
        if extra:
            errors.append(
                f"coverage-lean.json '{sub_k}' not subset of '{sup_k}': "
                f"{sorted(extra)}"
            )

    overlap = set(lean_cov["proved_canonical_predicates"]) & set(
        lean_cov["assumed_canonical_predicates"]
    )
    if overlap:
        errors.append(
            "coverage-lean.json 'proved_canonical_predicates' overlaps "
            f"'assumed_canonical_predicates': {sorted(overlap)}"
        )

    # Layer 1: .tsv manifests -> formal/Canonical/.
    manifests: dict[str, dict[str, str]] = {}
    all_manifest_ids: set[str] = set()
    for m_name, rel_path, pfx_col, id_col, grp_col in _MANIFEST_SPECS:
        tsv_path = repo_root / rel_path
        if not tsv_path.is_file():
            errors.append(f"missing manifest TSV: {rel_path}")
            manifests[m_name] = {}
            continue
        rows = _parse_manifest_rows(tsv_path, pfx_col, id_col, grp_col)
        manifests[m_name] = rows
        all_manifest_ids.update(rows.keys())

    covered_ids: set[str] = set()
    canonical_root = formal_src / "Canonical"
    if canonical_root.is_dir():
        for lean_file in sorted(canonical_root.rglob("*.lean")):
            bindings, bind_errs = _collect_manifest_bindings(lean_file)
            errors.extend(bind_errs)
            for tag_line, row_id, _key, _def_name in bindings:
                if row_id not in all_manifest_ids:
                    errors.append(
                        f"{lean_file.name}:{tag_line}: manifest row "
                        f"'{row_id}' not found in any .tsv manifest"
                    )
                else:
                    covered_ids.add(row_id)

    # Layer 3: C codebase -> formal/Design/ module matrix.
    c_trees = _scan_production_c_files(repo_root)
    all_c_files = [f for files in c_trees.values() for f in files]
    c_index = {_norm_c_key(f): f for f in all_c_files}
    design_modules = _scan_design_modules(formal_src, c_index)

    # Layer 4: LLVM IR lift consistency.
    extracted_fns: list[str] = lean_cov["extracted_functions"]
    ir_proved_ext: list[str] = lean_cov["ir_proved_extracted_functions"]
    ir_proof_thms: list[str] = lean_cov["ir_proof_theorems"]
    lifts = meta.get("llvm_lifts", [])
    if not isinstance(lifts, list):
        errors.append("formal-meta.json 'llvm_lifts' must be a list")
        lifts = []
    lifts_by_src: dict[str, str] = {}
    for lift in lifts:
        src_rel = str(lift.get("source", ""))
        lean_mod = str(lift.get("lean_module", ""))
        if not src_rel or not (repo_root / src_rel).is_file():
            errors.append(f"registered LLVM lift source missing: '{src_rel}'")
            continue
        lifts_by_src[src_rel] = lean_mod
        mod_fns = [f for f in extracted_fns if f.startswith(f"{lean_mod}.")]
        if not mod_fns:
            errors.append(
                f"registered LLVM lift '{lean_mod}' exported zero functions"
            )
        ir_prefix = (
            "Design." + lean_mod.removeprefix("Extracted.") + "IRProof."
        )
        if not any(t.startswith(ir_prefix) for t in ir_proof_thms):
            errors.append(
                f"registered LLVM lift '{lean_mod}' has zero theorems in "
                f"'{ir_prefix[:-1]}'"
            )

    # Layer 5: Exported vector headers -> QEMU tests.
    vec_exports = meta.get("vector_exports", [])
    if not isinstance(vec_exports, list):
        errors.append("formal-meta.json 'vector_exports' must be a list")
        vec_exports = []
    vec_info_by_c: dict[str, dict[str, object]] = {}
    wired_headers = 0
    for vec in vec_exports:
        out_rel = str(vec.get("output", ""))
        hdr_path = formal_build / "vectors" / out_rel
        if not out_rel or not hdr_path.is_file():
            errors.append(f"missing exported vector header: {hdr_path}")
            continue
        consumers = _find_vector_consumers(repo_root, out_rel)
        if not consumers:
            errors.append(
                f"orphan exported vector header '{out_rel}' is not "
                f"#include'd by any file under tests/"
            )
        else:
            wired_headers += 1
        hdr_text = hdr_path.read_text(encoding="utf-8", errors="ignore")
        vm = _VECTOR_COUNT_RE.search(hdr_text)
        tm = _TRACE_COUNT_RE.search(hdr_text)
        lean_mod = str(vec.get("lean_module", ""))
        mod_key = lean_mod.removeprefix("Design.").removesuffix(
            "ExportVectors"
        )
        c_rel = c_index.get(
            _norm_c_key(mod_key.replace(".", "/")),
            out_rel.removesuffix("_vectors.h") + ".c",
        )
        vec_info_by_c[c_rel] = {
            "header": out_rel,
            "vectors": int(vm.group(1)) if vm else 0,
            "lean_traces": int(tm.group(1)) if tm else 0,
            "consumers": consumers,
        }

    # Layer 6: Hybrid SWR_ counts and optional LLVM C coverage cross-reference.
    cur_ver = needs_data.get("current_version")
    versions_obj = needs_data.get("versions")
    if (
        not isinstance(versions_obj, dict)
        or cur_ver not in versions_obj
        or not isinstance(versions_obj[cur_ver].get("needs"), dict)
    ):
        errors.append(
            "needs.json missing valid versions[current_version].needs"
        )
        needs_map: dict[str, dict[str, object]] = {}
    else:
        needs_map = versions_obj[cur_ver]["needs"]
    canon_swr = sum(
        1
        for item in needs_map.values()
        if str(item.get("docname", "")).startswith("formal/Canonical/")
    )
    design_swr = sum(
        1
        for item in needs_map.values()
        if str(item.get("docname", "")).startswith("formal/Design/")
    )

    if llvm_cov_summaries is None:
        llvm_cov_summaries = [
            repo_root / "build" / "x86-64-cov" / "coverage" / "summary.txt",
            repo_root / "build" / "arm64-cov" / "coverage" / "summary.txt",
        ]
    llvm_cov_map = _parse_llvm_cov_summary(llvm_cov_summaries, repo_root)

    if report_path is not None:
        c_file_set = set(all_c_files)
        total_c = len(all_c_files)
        matched_mods = [
            m for k, m in design_modules.items() if k in c_file_set
        ]
        with_spec = sum(1 for m in matched_mods if m["spec"])
        with_model = sum(1 for m in matched_mods if m["model"])
        with_proof = sum(1 for m in matched_mods if m["proof"])
        with_ir = sum(1 for m in matched_mods if m["ir_proof"])
        with_vec = sum(1 for m in matched_mods if m["vectors"])

        lines: list[str] = [
            "# Formal Verification Coverage Report (Work-in-Progress Target)",
        ]
        for m_name, _rel, _pc, _ic, _gc in _MANIFEST_SPECS:
            m_rows = manifests[m_name]
            m_cov = sum(1 for rid in m_rows if rid in covered_ids)
            lines.append(f"manifest_{m_name}_rows: {m_cov}/{len(m_rows)}")

        lines.extend(
            [
                f"canonical_predicates_proved: "
                f"{len(lean_cov['proved_canonical_predicates'])}/"
                f"{len(lean_cov['canonical_predicates'])}",
                f"canonical_predicates_assumed: "
                f"{len(lean_cov['assumed_canonical_predicates'])}/"
                f"{len(lean_cov['canonical_predicates'])}",
                f"design_spec_predicates_proved: "
                f"{len(lean_cov['proved_design_spec_predicates'])}/"
                f"{len(lean_cov['design_spec_predicates'])}",
                f"c_files_in_scope: {total_c} "
                f"(kernel={len(c_trees['kernel'])} "
                f"servers={len(c_trees['servers'])} "
                f"libc={len(c_trees['libc'])} "
                f"bin={len(c_trees['bin'])})",
                f"design_modules_with_spec: {with_spec}/{total_c}",
                f"design_modules_with_model: {with_model}/{total_c}",
                f"design_modules_with_proof: {with_proof}/{total_c}",
                f"design_modules_with_ir_proof: {with_ir}/{total_c}",
                f"design_modules_with_vectors: {with_vec}/{total_c}",
                f"design_model_functions_proved: "
                f"{len(lean_cov['proof_referenced_model_functions'])}/"
                f"{len(lean_cov['design_model_functions'])}",
                f"design_model_functions_ir_proved: "
                f"{len(lean_cov['ir_proved_model_functions'])}/"
                f"{len(lean_cov['design_model_functions'])}",
                f"extracted_functions_ir_proved: "
                f"{len(ir_proved_ext)}/{len(extracted_fns)}",
                f"proof_theorems: {len(lean_cov['proof_theorems'])}",
                f"ir_proof_theorems: {len(ir_proof_thms)}",
                f"exported_vector_headers_wired: "
                f"{wired_headers}/{len(vec_exports)}",
                f"formal_swr_exported: {len(needs_map)} "
                f"(canonical={canon_swr}, design={design_swr})",
                "",
                "## Design Module Matrix",
            ]
        )

        for c_rel in sorted(design_modules.keys()):
            mod = design_modules[c_rel]
            lift_mod = lifts_by_src.get(c_rel, "")
            ir_detail = _yn(bool(mod["ir_proof"]))
            if lift_mod:
                m_ext = [
                    f for f in extracted_fns if f.startswith(f"{lift_mod}.")
                ]
                m_proved = [
                    f for f in ir_proved_ext if f.startswith(f"{lift_mod}.")
                ]
                ir_detail += f" ({len(m_proved)}/{len(m_ext)} fns)"
            vec_detail = _yn(bool(mod["vectors"]))
            if c_rel in vec_info_by_c:
                vi = vec_info_by_c[c_rel]
                cons = ", ".join(vi["consumers"])
                vec_detail += (
                    f" ({vi['vectors']} C, {vi['lean_traces']} Lean events; "
                    f"tests: {cons})"
                )
            cov_detail = llvm_cov_map.get(c_rel, "not-run")
            lines.append(
                f"{c_rel}: Spec={_yn(bool(mod['spec']))} "
                f"Model={_yn(bool(mod['model']))} "
                f"Proof={_yn(bool(mod['proof']))} "
                f"IRProof={ir_detail} "
                f"Vectors={vec_detail} "
                f"LLVM_Cov={cov_detail}"
            )

        lines.extend(["", "## Assumed Hardware Preconditions"])
        for item in sorted(lean_cov["assumed_canonical_predicates"]):
            lines.append(item)

        lines.extend(["", "## Unproved Canonical and Design Spec Predicates"])
        unproved_canon = sorted(
            set(lean_cov["canonical_predicates"])
            - set(lean_cov["proved_canonical_predicates"])
        )
        unproved_spec = sorted(
            set(lean_cov["design_spec_predicates"])
            - set(lean_cov["proved_design_spec_predicates"])
        )
        for item in unproved_canon + unproved_spec:
            lines.append(item)

        lines.extend(["", "## Unproved Extracted LLVM IR Functions"])
        for item in sorted(set(extracted_fns) - set(ir_proved_ext)):
            lines.append(item)

        lines.extend(["", "## Manifest Coverage by Group"])
        for m_name, _rel, _pc, _ic, _gc in _MANIFEST_SPECS:
            m_rows = manifests[m_name]
            groups: dict[str, list[str]] = {}
            for rid, grp in m_rows.items():
                groups.setdefault(grp, []).append(rid)
            for grp in sorted(groups.keys()):
                g_ids = groups[grp]
                g_cov = sum(1 for rid in g_ids if rid in covered_ids)
                lines.append(f"{m_name}/{grp}: {g_cov}/{len(g_ids)}")

        lines.extend(["", "## Covered Manifest Rows"])
        for rid in sorted(covered_ids):
            lines.append(rid)
        lines.append("")

        report_path.parent.mkdir(parents=True, exist_ok=True)
        report_path.write_text("\n".join(lines), encoding="utf-8")

    return errors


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

    p_cov = sub.add_parser("coverage")
    p_cov.add_argument("--repo-root", type=Path, required=True)
    p_cov.add_argument("--formal-src", type=Path, required=True)
    p_cov.add_argument("--formal-build", type=Path, required=True)
    p_cov.add_argument("--lean-coverage", type=Path, required=True)
    p_cov.add_argument("--needs-json", type=Path, required=True)
    p_cov.add_argument("--meta-json", type=Path, required=True)
    p_cov.add_argument("--report", type=Path, default=None)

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
    elif args.cmd == "coverage":
        errors = check_formal_coverage(
            repo_root=args.repo_root,
            formal_src=args.formal_src,
            formal_build=args.formal_build,
            lean_coverage_json=args.lean_coverage,
            needs_json=args.needs_json,
            meta_json=args.meta_json,
            report_path=args.report,
        )
    else:
        errors = check_source_clean(args.src_root)

    for err in errors:
        print(f"ERROR: {err}", file=sys.stderr)
    return 1 if errors else 0


if __name__ == "__main__":
    raise SystemExit(main())
