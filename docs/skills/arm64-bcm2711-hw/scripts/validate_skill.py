#!/usr/bin/env python3
##
# @file     validate_skill.py
# @brief    Offline validator for the arm64-bcm2711-hw skill and manifest
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Validate arm64-bcm2711-hw skill structure, copyright hygiene, and code."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

SKILL_DIR = Path(__file__).resolve().parents[1]
REPO_ROOT = SKILL_DIR.parents[2]
SKILL_MD = SKILL_DIR / "SKILL.md"
MANIFEST = SKILL_DIR / "references" / "arm64-bcm2711-manifest.tsv"

SPEC_PREFIXES = {
    "ARM_ARM": "https://developer.arm.com/documentation/ddi0487/",
    "GICV2_ARCH": "https://developer.arm.com/documentation/ihi0048/",
    "GIC400_TRM": "https://developer.arm.com/documentation/ddi0471/",
    "PL011_TRM": "https://developer.arm.com/documentation/ddi0183/",
    "BCM2711_PERIPH": "https://datasheets.raspberrypi.com/bcm2711/",
    "AAPCS64": "https://github.com/ARM-software/abi-aa/",
    "AAELF64": "https://github.com/ARM-software/abi-aa/",
    "RPI_MBOX": "https://github.com/raspberrypi/firmware/wiki/",
}

CATEGORIES = frozenset(
    {
        "chapter",
        "sysreg",
        "bitfield",
        "exception",
        "mmu_desc",
        "register",
        "intid",
        "mmio_window",
        "mailbox_tag",
        "abi_rule",
        "relocation",
    }
)

SCOPE_GROUPS = frozenset(
    {
        "CORE_EL",
        "CORE_MMU",
        "CORE_TIMER",
        "CORE_EXC",
        "GIC400",
        "PL011",
        "BCM2711_MAP",
        "BCM2711_GPIO",
        "BCM2711_MBOX",
        "BCM2711_PCIE",
        "ABI64",
    }
)

MAX_SKILL_LINES = 400
MAX_SKILL_TOKENS = 4000
EM_DASHES = ("\u2014", "\u2013")
HTML_TAG_RE = re.compile(r"</?[a-zA-Z][a-zA-Z0-9]*(\s[^<>]*)?/?>")
FENCE_RE = re.compile(r"^[ \t]*(```|~~~)")
COMPLIANCE_RE = re.compile(
    r"\b(?:Arm|ARMv8|BCM2711)[- ]+(?:certified|conformant|compliant)\b",
    re.IGNORECASE,
)


class Report:
    """Collect pass and fail gate records."""

    def __init__(self) -> None:
        self.failures = 0

    def ok(self, gate: str, message: str) -> None:
        print(f"PASS [{gate}] {message}")

    def fail(self, gate: str, message: str) -> None:
        self.failures += 1
        print(f"FAIL [{gate}] {message}")

    def check(self, gate: str, cond: bool, ok_msg: str, fail_msg: str) -> None:
        if cond:
            self.ok(gate, ok_msg)
        else:
            self.fail(gate, fail_msg)


def load_manifest(path: Path) -> list[dict[str, str]]:
    """Parse the 7-column TSV manifest."""
    rows: list[dict[str, str]] = []
    keys = (
        "spec_id",
        "section",
        "identifier",
        "category",
        "scope_group",
        "factual_value",
        "canonical_url",
    )
    for raw in path.read_text(encoding="utf-8").splitlines():
        if not raw or raw.startswith("#"):
            continue
        cols = raw.split("\t")
        if len(cols) != len(keys):
            rows.append({"_bad_cols": str(len(cols)), "_raw": raw})
            continue
        rows.append(dict(zip(keys, cols)))
    return rows


def gate_manifest(rows: list[dict[str, str]], report: Report) -> None:
    """Validate manifest schema, uniqueness, and canonical URL prefixes."""
    gate = "manifest"
    seen: set[tuple[str, str]] = set()
    problems = 0
    for row in rows:
        if "_bad_cols" in row:
            report.fail(gate, f"wrong column count ({row['_bad_cols']})")
            problems += 1
            continue
        spec_id = row["spec_id"]
        ident = row["identifier"]
        where = f"{spec_id}:{ident}"
        if spec_id not in SPEC_PREFIXES:
            report.fail(gate, f"{where}: unknown spec_id")
            problems += 1
            continue
        if row["category"] not in CATEGORIES:
            report.fail(gate, f"{where}: unknown category {row['category']}")
            problems += 1
        if row["scope_group"] not in SCOPE_GROUPS:
            report.fail(gate, f"{where}: unknown scope {row['scope_group']}")
            problems += 1
        key = (spec_id, ident)
        if key in seen:
            report.fail(gate, f"{where}: duplicate identifier")
            problems += 1
        seen.add(key)
        if not row["canonical_url"].startswith(SPEC_PREFIXES[spec_id]):
            report.fail(gate, f"{where}: URL prefix mismatch")
            problems += 1
        if not row["section"] or not row["factual_value"]:
            report.fail(gate, f"{where}: empty section or factual_value")
            problems += 1
    if not problems:
        report.ok(gate, f"manifest schema OK ({len(rows)} factual rows)")


def gate_skill_lint(report: Report) -> None:
    """Validate SKILL.md context budget, frontmatter, and legal notices."""
    gate = "skill"
    text = SKILL_MD.read_text(encoding="utf-8")
    lines = text.count("\n")
    tokens = len(text) // 4
    report.check(
        gate,
        lines < MAX_SKILL_LINES,
        f"SKILL.md has {lines} lines (< {MAX_SKILL_LINES})",
        f"SKILL.md has {lines} lines",
    )
    report.check(
        gate,
        tokens < MAX_SKILL_TOKENS,
        f"SKILL.md token estimate is {tokens} (< {MAX_SKILL_TOKENS})",
        f"SKILL.md token estimate is {tokens}",
    )
    parts = text.split("---", 2)
    name_ok = (
        len(parts) >= 3
        and re.search(r"^name: arm64-bcm2711-hw$", parts[1], re.M) is not None
    )
    report.check(
        gate,
        name_ok,
        "frontmatter name is arm64-bcm2711-hw",
        "frontmatter name is missing or wrong",
    )
    dashes = [ch for ch in EM_DASHES if ch in text]
    report.check(
        gate,
        not dashes,
        "SKILL.md uses no em-dashes or en-dashes",
        f"SKILL.md contains dashes: {dashes}",
    )
    flat = " ".join(text.split())
    tm_ok = (
        "Arm\u00ae" in flat
        and "Raspberry Pi\u00ae" in flat
        and "Broadcom\u00ae" in flat
        and "implies no endorsement" in flat
    )
    report.check(
        gate,
        tm_ok,
        "SKILL.md carries trademark and non-endorsement notices",
        "trademark or non-endorsement notice is missing",
    )
    claims = COMPLIANCE_RE.findall(text)
    report.check(
        gate,
        not claims,
        "SKILL.md makes no certification or compliance claims",
        f"prohibited claims found: {claims}",
    )


def gate_originality(report: Report) -> None:
    """Ensure no scraped HTML fragments exist in the skill directory."""
    gate = "prose"
    offenders: list[str] = []
    files = 0
    for path in sorted(SKILL_DIR.rglob("*")):
        if not path.is_file() or path.suffix not in (".md", ".tsv"):
            continue
        files += 1
        text = path.read_text(encoding="utf-8")
        if path.suffix == ".md":
            fence = False
            clean: list[str] = []
            for line in text.splitlines():
                if FENCE_RE.match(line):
                    fence = not fence
                    continue
                if not fence:
                    clean.append(line)
            text = re.sub(r"`[^`]*`", " ", "\n".join(clean))
        if HTML_TAG_RE.search(text):
            offenders.append(str(path.relative_to(SKILL_DIR)))
    report.check(
        gate,
        not offenders,
        f"no specification HTML fragments in {files} skill files",
        f"HTML fragments found in: {offenders}",
    )


def gate_repo_audit(report: Report) -> None:
    """Verify key arm64 source constants match manifest facts."""
    gate = "repo-audit"
    checks = [
        (
            REPO_ROOT / "kernel/arch/arm64/pl011.c",
            r"#define\s+PL011_CR_TXE\s+0x100u",
            "PL011_CR_TXE == 0x100u (bit 8)",
        ),
        (
            REPO_ROOT / "kernel/arch/arm64/pl011.c",
            r"#define\s+PL011_CR_RXE\s+0x200u",
            "PL011_CR_RXE == 0x200u (bit 9)",
        ),
        (
            REPO_ROOT / "kernel/arch/arm64/arm64.h",
            r"#define\s+ARM64_GICD_BASE\s+0xFF841000ULL",
            "ARM64_GICD_BASE == 0xFF841000",
        ),
        (
            REPO_ROOT / "kernel/arch/arm64/arm64.h",
            r"#define\s+ARM64_GICC_BASE\s+0xFF842000ULL",
            "ARM64_GICC_BASE == 0xFF842000",
        ),
        (
            REPO_ROOT / "kernel/arch/arm64/arm64.h",
            r"#define\s+ARM64_GIC_PPI_CNTP\s+30u",
            "ARM64_GIC_PPI_CNTP == 30",
        ),
        (
            REPO_ROOT / "libc/arch/arm64/include/sys/arch/syscall.h",
            r'"\+r"\(_a0\)',
            'arm64 syscall wrappers use "+r"(_a0)',
        ),
        (
            REPO_ROOT / "servers/blkdrv/arch/arm64/emmc2_sdhci.c",
            r"#define\s+EMMC2_BASE\s+0xFE340000ULL",
            "EMMC2_BASE == 0xFE340000",
        ),
        (
            REPO_ROOT / "servers/blkdrv/arch/arm64/emmc2_sdhci.c",
            r"#define\s+EMMC2_GIC_INTID\s+158u",
            "EMMC2_GIC_INTID == 158 (SPI 126 + 32)",
        ),
    ]
    for path, pattern, label in checks:
        if not path.is_file():
            report.fail(gate, f"missing source file: {path}")
            continue
        text = path.read_text(encoding="utf-8")
        report.check(
            gate,
            re.search(pattern, text) is not None,
            label,
            f"mismatch for {label} in {path.relative_to(REPO_ROOT)}",
        )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--audit-repo",
        action="store_true",
        help="also verify kernel/arch/arm64 and libc/arch/arm64 constants",
    )
    args = parser.parse_args()

    if not MANIFEST.is_file():
        print(f"error: missing manifest {MANIFEST}", file=sys.stderr)
        return 2
    rows = load_manifest(MANIFEST)
    report = Report()
    gate_manifest(rows, report)
    gate_skill_lint(report)
    gate_originality(report)
    if args.audit_repo:
        gate_repo_audit(report)
    if report.failures:
        print(f"VALIDATION: FAILED ({report.failures} failures)")
        return 1
    print("VALIDATION: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
