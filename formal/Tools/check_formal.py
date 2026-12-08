##
# @file     check_formal.py
# @brief    CTest checks for formal/ needs.json, zero-sorry, and clean tree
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
    for forbidden in (
        ".lake",
        "lake-manifest.json",
        "needs.json",
        "watchdog_vectors.h",
        "Extracted",
        "Extracted.lean",
        "watchdog.ll",
        "llvm-lifter",
    ):
        if (src_root / forbidden).exists():
            errors.append(
                f"build artifact must not exist in source tree: "
                f"formal/{forbidden}"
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
    """Map identifier -> factual_value from `arm64-bcm2711-manifest.tsv`."""
    rows: dict[str, str] = {}
    for line in tsv_path.read_text(encoding="utf-8").splitlines():
        if not line or line.startswith("#"):
            continue
        cols = line.split("\t")
        if len(cols) >= 6:
            rows[cols[2]] = cols[5]
    return rows


def check_manifest_audit(src_root: Path, manifest_tsv: Path) -> list[str]:
    """Verify `formal/Specs/Bcm2711/PmWatchdog.lean` against `.tsv` manifest."""
    errors: list[str] = []
    spec_path = src_root / "Specs" / "Bcm2711" / "PmWatchdog.lean"
    if not spec_path.is_file():
        return [f"missing Lean spec: {spec_path}"]
    if not manifest_tsv.is_file():
        return [f"missing manifest TSV: {manifest_tsv}"]

    defs = _parse_lean_int_defs(spec_path)
    rows = _parse_manifest_tsv(manifest_tsv)

    required_rows = ("BCM2711_PM_BASE", "BCM2711_PM_RSTC", "BCM2711_PM_WDOG")
    for ident in required_rows:
        if ident not in rows:
            errors.append(f"manifest missing row '{ident}'")
    if errors:
        return errors

    pm_base_exp = int(rows["BCM2711_PM_BASE"].split(",")[0], 0)
    rstc_parts = rows["BCM2711_PM_RSTC"].split(",")
    rstc_addr_exp = int(rstc_parts[0], 0)
    rstc_kv = dict(p.split("=", 1) for p in rstc_parts[1:] if "=" in p)
    pwd_exp = int(rstc_kv["PM_PASSWORD"], 0)
    full_reset_exp = int(rstc_kv["WRCFG_FULL_RESET"], 0)

    wdog_row = rows["BCM2711_PM_WDOG"]
    wdog_parts = wdog_row.split(",")
    wdog_addr_exp = int(wdog_parts[0], 0)
    tps_match = re.search(r"(\d+)_ticks_per_sec", wdog_row)
    max_match = re.search(r"max_20bit=(0x[0-9A-Fa-f]+)", wdog_row)
    if not tps_match or not max_match:
        return ["manifest BCM2711_PM_WDOG missing tick rate or max_20bit"]
    tps_exp = int(tps_match.group(1), 10)
    max_ticks_exp = int(max_match.group(1), 0)

    required_defs = (
        "pmBase",
        "pmRstcOffset",
        "pmWdogOffset",
        "pmRstcAddr",
        "pmWdogAddr",
        "pmPassword",
        "pmRstcWrcfgFullReset",
        "pmWdogTicksPerSec",
        "pmWdogMaxTicks",
    )
    for name in required_defs:
        if name not in defs:
            errors.append(f"PmWatchdog.lean missing constant '{name}'")
    if errors:
        return errors

    rstc_actual = defs["pmBase"] + defs["pmRstcOffset"]
    wdog_actual = defs["pmBase"] + defs["pmWdogOffset"]
    checks = [
        ("pmBase", defs["pmBase"], pm_base_exp),
        ("pmBase + pmRstcOffset", rstc_actual, rstc_addr_exp),
        ("pmBase + pmWdogOffset", wdog_actual, wdog_addr_exp),
        ("pmRstcAddr", defs["pmRstcAddr"], rstc_addr_exp),
        ("pmWdogAddr", defs["pmWdogAddr"], wdog_addr_exp),
        ("pmPassword", defs["pmPassword"], pwd_exp),
        ("pmRstcWrcfgFullReset", defs["pmRstcWrcfgFullReset"], full_reset_exp),
        ("pmWdogTicksPerSec", defs["pmWdogTicksPerSec"], tps_exp),
        ("pmWdogMaxTicks", defs["pmWdogMaxTicks"], max_ticks_exp),
    ]
    for label, actual, expected in checks:
        if actual != expected:
            errors.append(
                f"PmWatchdog.lean {label} = {hex(actual)} does not match "
                f"manifest value {hex(expected)}"
            )
    return errors


def check_lifter_fail_closed(lifter_exe: Path) -> list[str]:
    """Verify `llvm-lifter` exits non-zero on unsupported LLVM IR inputs."""
    if not lifter_exe.is_file():
        return [f"missing llvm-lifter executable: {lifter_exe}"]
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
                    str(lifter_exe),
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
                    f"llvm-lifter unexpectedly accepted unsupported IR '{name}'"
                )
            if out_path.exists():
                errors.append(
                    f"llvm-lifter wrote output file on rejected IR '{name}'"
                )
    return errors


def write_extracted_root(out_path: Path, modules: list[str]) -> list[str]:
    """Generate `build/formal/lake-ws/Extracted.lean` importing lifted mods."""
    lines = [
        "-- Generated by formal/Tools/check_formal.py. Do not edit by hand.",
        "",
        *[f"import {mod}" for mod in modules],
        "",
    ]
    out_path.write_text("\n".join(lines), encoding="utf-8")
    return []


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

    p_audit = sub.add_parser("manifest-audit")
    p_audit.add_argument("src_root", type=Path)
    p_audit.add_argument("manifest_tsv", type=Path)

    p_fail = sub.add_parser("lifter-fail-closed")
    p_fail.add_argument("lifter_exe", type=Path)

    p_root = sub.add_parser("write-extracted-root")
    p_root.add_argument("out_path", type=Path)
    p_root.add_argument("modules", nargs="+")

    args = parser.parse_args(argv)
    if args.cmd == "needs":
        errors = check_needs_json(args.path)
    elif args.cmd == "no-sorry":
        errors = check_no_sorry(args.src_root)
    elif args.cmd == "manifest-audit":
        errors = check_manifest_audit(args.src_root, args.manifest_tsv)
    elif args.cmd == "lifter-fail-closed":
        errors = check_lifter_fail_closed(args.lifter_exe)
    elif args.cmd == "write-extracted-root":
        errors = write_extracted_root(args.out_path, args.modules)
    else:
        errors = check_source_clean(args.src_root)

    for err in errors:
        print(f"ERROR: {err}", file=sys.stderr)
    return 1 if errors else 0


if __name__ == "__main__":
    raise SystemExit(main())
