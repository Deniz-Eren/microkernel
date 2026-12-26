##
# @file     check_needs_audit.py
# @brief    Audit exported needs.json against all traceability model rules
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Standalone auditor for exported Sphinx-Needs `needs.json`."""

# need:: VER_DOCS_0001 COMP_DOCS_0001

from __future__ import annotations

import argparse
import json
import re
import sys
from datetime import date
from pathlib import Path
from typing import Any

REPO_ROOT = Path(__file__).resolve().parents[2]
SPHINX_CFG_DIR = REPO_ROOT / "config" / "sphinx"
if str(SPHINX_CFG_DIR) not in sys.path:
    sys.path.insert(0, str(SPHINX_CFG_DIR))

from needs_model import (  # noqa: E402
    ALLOWED_LINK_MATRIX,
    ENABLED_DECISION_TYPES,
    INACTIVE_STATUSES,
    INFORMATIONAL_TAG,
    NEEDS_LINKS,
    PLANNING_TYPES,
    STATUS_GROUPS,
    TAG_ID_RE,
    VER_METHOD_TAGS,
)

DOMAIN_LAYER_DIRS = frozenset(
    {
        "20-system",
        "30-architecture",
        "40-interfaces",
        "50-components",
        "60-verification",
    }
)
DOMAIN_SCOPED_TYPES = frozenset({"sys", "swr", "arc", "icd", "comp", "ver"})
SKIP_DOMAIN_FILENAMES = frozenset({"index", "traceability", "code-trace"})
TASK_PLAN_REQUIRED_KEYS = ("id", "status", "created", "updated")
ISO_DATE_RE = re.compile(r"^[0-9]{4}-[0-9]{2}-[0-9]{2}$")
MD_FENCE_RE = re.compile(r"^([ ]{0,3})(`{3,}|~{3,})(.*)$")
MD_TASK_DIR_RE = re.compile(r"^\{task\}(?:\s|$)")
RST_TASK_DIR_RE = re.compile(r"^[ ]*\.\.\s+task::(?:\s|$)")


def _load_needs_map(needs_json_path: Path) -> dict[str, dict[str, Any]]:
    data = json.loads(needs_json_path.read_text(encoding="utf-8"))
    versions = data.get("versions", {})
    if not versions:
        return {}
    current_ver = data.get("current_version")
    if current_ver and current_ver in versions:
        return dict(versions[current_ver].get("needs", {}))
    first_key = next(iter(versions))
    return dict(versions[first_key].get("needs", {}))


def _doc_rel_path(need: dict[str, Any]) -> str:
    docname = str(need.get("docname", ""))
    return f"docs/{docname}.md" if docname else "<unknown>"


def _need_line(need: dict[str, Any]) -> int:
    ln = need.get("lineno")
    return int(ln) if isinstance(ln, int) and ln > 0 else 1


def _extract_domain(need_id: str) -> str | None:
    parts = need_id.split("_")
    if len(parts) < 3:
        return None
    return parts[1]


def _task_plan_rel_path(md_path: Path, repo_root: Path) -> str:
    try:
        return md_path.resolve().relative_to(repo_root.resolve()).as_posix()
    except ValueError:
        return f"docs/records/tasks/{md_path.name}"


def _strip_yaml_comment(raw: str) -> str:
    in_single = False
    in_double = False
    escaped = False
    for idx, ch in enumerate(raw):
        if escaped:
            escaped = False
            continue
        if ch == "\\" and in_double:
            escaped = True
            continue
        if ch == "'" and not in_double:
            in_single = not in_single
        elif ch == '"' and not in_single:
            in_double = not in_double
        elif ch == "#" and not in_single and not in_double:
            if idx == 0 or raw[idx - 1].isspace():
                return raw[:idx].rstrip()
    return raw.rstrip()


def _unquote_yaml_scalar(raw: str) -> str | None:
    val = raw.strip()
    if not val:
        return ""
    if (val.startswith('"') and val.endswith('"')) or (
        val.startswith("'") and val.endswith("'")
    ):
        if len(val) < 2:
            return None
        body = val[1:-1]
        if val[0] == '"':
            return body.replace('\\"', '"').replace("\\\\", "\\")
        return body.replace("''", "'")
    if val.startswith('"') or val.startswith("'"):
        return None
    return val


def _is_valid_iso_date(value: str) -> bool:
    if not ISO_DATE_RE.fullmatch(value):
        return False
    try:
        date.fromisoformat(value)
    except ValueError:
        return False
    return True


def _parse_task_frontmatter(
    lines: list[str],
) -> tuple[dict[str, tuple[str, int]], int | None, list[tuple[int, str]]]:
    """Parse leading YAML frontmatter into `(fields, body_start, errors)`."""
    if not lines or lines[0].strip() != "---":
        return (
            {},
            None,
            [(1, "missing YAML frontmatter header (must start with '---')")],
        )

    close_idx: int | None = None
    for idx in range(1, len(lines)):
        if lines[idx].strip() == "---":
            close_idx = idx
            break
    if close_idx is None:
        return (
            {},
            None,
            [(1, "unterminated YAML frontmatter header (missing '---')")],
        )

    fields: dict[str, tuple[str, int]] = {}
    errors: list[tuple[int, str]] = []
    for idx in range(1, close_idx):
        line_no = idx + 1
        cleaned = _strip_yaml_comment(lines[idx])
        if not cleaned.strip():
            continue
        if ":" not in cleaned:
            errors.append(
                (line_no, "invalid YAML frontmatter line (expected key: value)")
            )
            continue
        key, _, rest = cleaned.partition(":")
        key = key.strip()
        if not key:
            errors.append((line_no, "empty key in YAML frontmatter"))
            continue
        if key in fields:
            errors.append((line_no, f"duplicate YAML frontmatter key '{key}'"))
            continue
        scalar = _unquote_yaml_scalar(rest)
        if scalar is None:
            errors.append(
                (line_no, f"unterminated quote in frontmatter key '{key}'")
            )
            continue
        fields[key] = (scalar, line_no)

    return fields, close_idx + 1, errors


def _find_duplicate_task_directives(
    lines: list[str], body_start: int
) -> list[int]:
    """Return 1-based line numbers of top-level `{task}` directives."""
    dup_lines: list[int] = []
    open_fence: tuple[str, int] | None = None
    for idx in range(body_start, len(lines)):
        raw = lines[idx]
        line_no = idx + 1
        m_fence = MD_FENCE_RE.match(raw)
        if open_fence is not None:
            if (
                m_fence
                and m_fence.group(2)[0] == open_fence[0]
                and len(m_fence.group(2)) >= open_fence[1]
                and not m_fence.group(3).strip()
            ):
                open_fence = None
            continue
        if m_fence:
            info = m_fence.group(3).strip()
            if MD_TASK_DIR_RE.match(info):
                dup_lines.append(line_no)
            open_fence = (m_fence.group(2)[0], len(m_fence.group(2)))
            continue
        if RST_TASK_DIR_RE.match(raw):
            dup_lines.append(line_no)
    return dup_lines


def audit_task_plans(
    needs: dict[str, dict[str, Any]],
    tasks_dir: Path,
    repo_root: Path = REPO_ROOT,
) -> list[tuple[str, int, str]]:
    """Audit optional `docs/records/tasks/<TSK_ID>.md` files against needs."""
    if not tasks_dir.is_dir():
        return []

    findings: list[tuple[str, int, str]] = []
    planning_statuses = set(STATUS_GROUPS["planning"])
    valid_statuses = ", ".join(STATUS_GROUPS["planning"])

    for md_path in sorted(tasks_dir.glob("*.md")):
        rel_path = _task_plan_rel_path(md_path, repo_root)
        stem = md_path.stem
        if not (stem.startswith("TSK_") and TAG_ID_RE.fullmatch(stem)):
            findings.append(
                (
                    rel_path,
                    1,
                    f"task plan filename '{md_path.name}' does not match "
                    "configured TSK_ ID format",
                )
            )

        lines = md_path.read_text(encoding="utf-8").splitlines()
        fields, body_start, fm_errors = _parse_task_frontmatter(lines)
        for err_line, err_msg in fm_errors:
            findings.append((rel_path, err_line, err_msg))
        if body_start is None:
            continue

        for req_key in TASK_PLAN_REQUIRED_KEYS:
            if req_key not in fields:
                findings.append(
                    (
                        rel_path,
                        1,
                        f"YAML frontmatter missing required key '{req_key}'",
                    )
                )

        if "id" in fields:
            fm_id, id_line = fields["id"]
            if not fm_id:
                findings.append(
                    (
                        rel_path,
                        id_line,
                        "YAML frontmatter 'id' must not be empty",
                    )
                )
            elif fm_id != stem:
                findings.append(
                    (
                        rel_path,
                        id_line,
                        f"frontmatter id '{fm_id}' does not match filename "
                        f"'{md_path.name}'",
                    )
                )

        if "status" in fields:
            fm_status, status_line = fields["status"]
            if fm_status not in planning_statuses:
                findings.append(
                    (
                        rel_path,
                        status_line,
                        f"invalid planning status '{fm_status}' "
                        f"(expected one of: {valid_statuses})",
                    )
                )

        for date_key in ("created", "updated"):
            if date_key in fields:
                date_val, date_line = fields[date_key]
                if not _is_valid_iso_date(date_val):
                    findings.append(
                        (
                            rel_path,
                            date_line,
                            f"invalid ISO date '{date_val}' for '{date_key}' "
                            "(expected YYYY-MM-DD)",
                        )
                    )

        fm_id_val, fm_id_line = fields.get("id", ("", 1))
        canonical_id = fm_id_val or stem
        if canonical_id:
            if canonical_id not in needs:
                findings.append(
                    (
                        rel_path,
                        fm_id_line,
                        f"{canonical_id}: task plan has no canonical task "
                        "entry in TASKS.md or HISTORY.md",
                    )
                )
            else:
                canonical = needs[canonical_id]
                canonical_type = str(canonical.get("type", ""))
                if canonical_type != "task":
                    findings.append(
                        (
                            rel_path,
                            fm_id_line,
                            f"{canonical_id}: canonical item has type "
                            f"'{canonical_type}', expected 'task'",
                        )
                    )
                elif "status" in fields:
                    fm_status, status_line = fields["status"]
                    canonical_status = str(canonical.get("status", ""))
                    if (
                        fm_status in planning_statuses
                        and fm_status != canonical_status
                    ):
                        findings.append(
                            (
                                rel_path,
                                status_line,
                                f"{canonical_id}: frontmatter status "
                                f"'{fm_status}' does not match canonical task "
                                f"status '{canonical_status}' in "
                                f"{_doc_rel_path(canonical)}",
                            )
                        )

        for dup_line in _find_duplicate_task_directives(lines, body_start):
            findings.append(
                (
                    rel_path,
                    dup_line,
                    "task plan file must not contain duplicate {task} "
                    "directives",
                )
            )

    return sorted(findings)


def audit_needs(
    needs: dict[str, dict[str, Any]],
    tasks_dir: Path | None = None,
) -> list[tuple[str, int, str]]:
    """Audit needs dictionary and optional task plan files."""
    findings: list[tuple[str, int, str]] = []
    findings: list[tuple[str, int, str]] = []
    link_names = list(NEEDS_LINKS.keys())
    inactive = set(INACTIVE_STATUSES)
    ver_tags_set = set(VER_METHOD_TAGS)
    domains_by_doc: dict[str, tuple[int, set[str]]] = {}

    for need_id, need in sorted(needs.items()):
        ntype = str(need.get("type", ""))
        status = str(need.get("status", ""))
        tags = list(need.get("tags", []))
        doc_path = _doc_rel_path(need)
        docname = str(need.get("docname", ""))
        line_no = _need_line(need)

        # 1-3. Forward links, back-links, missing targets, and link matrix
        for link in link_names:
            targets = list(need.get(link, []))
            back_key = f"{link}_back"
            allowed_pairs = ALLOWED_LINK_MATRIX.get(link, frozenset())
            for target_id in targets:
                if target_id not in needs:
                    findings.append(
                        (
                            doc_path,
                            line_no,
                            f"{need_id}: {link} targets missing ID "
                            f"'{target_id}'",
                        )
                    )
                    continue
                target = needs[target_id]
                target_type = str(target.get("type", ""))
                if (ntype, target_type) not in allowed_pairs:
                    findings.append(
                        (
                            doc_path,
                            line_no,
                            f"{need_id}: disallowed {link} link from "
                            f"'{ntype}' to '{target_type}' ({target_id})",
                        )
                    )
                target_back = list(target.get(back_key, []))
                if need_id not in target_back:
                    findings.append(
                        (
                            doc_path,
                            line_no,
                            f"{need_id}: {link} -> {target_id} missing "
                            f"back-link in {back_key}",
                        )
                    )

            for src_id in list(need.get(back_key, [])):
                if src_id not in needs:
                    findings.append(
                        (
                            doc_path,
                            line_no,
                            f"{need_id}: {back_key} references missing ID "
                            f"'{src_id}'",
                        )
                    )
                elif need_id not in list(needs[src_id].get(link, [])):
                    findings.append(
                        (
                            doc_path,
                            line_no,
                            f"{need_id}: {back_key} <- {src_id} has no "
                            f"matching forward {link}",
                        )
                    )

        # 4. Coverage, method tags, and planning direction
        if status not in inactive:
            if (
                ntype in ("sys", "swr")
                and INFORMATIONAL_TAG not in tags
                and not need.get("verifies_back")
            ):
                findings.append(
                    (
                        doc_path,
                        line_no,
                        f"{need_id}: active {ntype} has no verifying item",
                    )
                )
            if ntype == "swr" and not need.get("derives"):
                findings.append(
                    (
                        doc_path,
                        line_no,
                        f"{need_id}: active swr has no derives link",
                    )
                )
            if (
                ntype in ("arc", "icd", "comp")
                and not need.get("satisfies")
                and not need.get("refines")
            ):
                findings.append(
                    (
                        doc_path,
                        line_no,
                        f"{need_id}: floating {ntype} has neither satisfies "
                        "nor refines link",
                    )
                )
            if ntype == "ver":
                if not need.get("verifies"):
                    findings.append(
                        (
                            doc_path,
                            line_no,
                            f"{need_id}: orphan ver has no verifies link",
                        )
                    )
                method_tags = [t for t in tags if t in ver_tags_set]
                if len(method_tags) != 1:
                    findings.append(
                        (
                            doc_path,
                            line_no,
                            f"{need_id}: ver must have exactly 1 method tag "
                            f"(found {len(method_tags)})",
                        )
                    )
            if "bdr" in ENABLED_DECISION_TYPES:
                if (
                    ntype == "bdr"
                    and status == "accepted"
                    and not need.get("drives")
                    and not need.get("governs")
                ):
                    findings.append(
                        (
                            doc_path,
                            line_no,
                            f"{need_id}: accepted bdr has no drives or "
                            "governs link",
                        )
                    )
                if (
                    ntype == "sys"
                    and status == "active"
                    and not need.get("drives_back")
                ):
                    findings.append(
                        (
                            doc_path,
                            line_no,
                            f"{need_id}: active sys has no upstream bdr "
                            "(drives_back)",
                        )
                    )

            if ntype not in PLANNING_TYPES:
                for target_id in list(need.get("traces", [])):
                    if target_id.startswith(("TSK_", "RDM_")):
                        findings.append(
                            (
                                doc_path,
                                line_no,
                                f"{need_id}: normative/record item must not "
                                f"trace planning entry '{target_id}'",
                            )
                        )

        if (
            ntype in ENABLED_DECISION_TYPES
            and status == "superseded"
            and not need.get("supersedes_back")
        ):
            findings.append(
                (
                    doc_path,
                    line_no,
                    f"{need_id}: superseded decision has no successor",
                )
            )

        # 5. Missing or unexpected parent item (catches unclosed MyST fences)
        parents: list[str] = []
        single_parent = need.get("parent_need")
        if isinstance(single_parent, str) and single_parent:
            parents.append(single_parent)
        for multi_parent in need.get("parent_needs") or []:
            if isinstance(multi_parent, str) and multi_parent not in parents:
                parents.append(multi_parent)
        for parent in parents:
            if parent not in needs:
                findings.append(
                    (
                        doc_path,
                        line_no,
                        f"{need_id}: parent_need '{parent}' does not exist",
                    )
                )
            else:
                findings.append(
                    (
                        doc_path,
                        line_no,
                        f"{need_id}: unexpectedly nested inside '{parent}' "
                        "(check for an unclosed MyST fence)",
                    )
                )

        # 6. Domain file check
        doc_parts = Path(docname).parts if docname else ()
        if (
            ntype in DOMAIN_SCOPED_TYPES
            and len(doc_parts) == 2
            and doc_parts[0] in DOMAIN_LAYER_DIRS
            and doc_parts[1] not in SKIP_DOMAIN_FILENAMES
        ):
            dom = _extract_domain(need_id)
            if dom is not None:
                entry = domains_by_doc.setdefault(docname, (line_no, set()))
                entry[1].add(dom)
                if dom.lower() != doc_parts[1]:
                    findings.append(
                        (
                            doc_path,
                            line_no,
                            f"{need_id}: domain '{dom}' does not match "
                            f"filename '{doc_parts[1]}.md'",
                        )
                    )

        # 7. Decision filename check
        if ntype in ENABLED_DECISION_TYPES and doc_parts:
            stem = doc_parts[-1]
            if stem != need_id:
                findings.append(
                    (
                        doc_path,
                        line_no,
                        f"{need_id}: decision filename '{stem}.md' does not "
                        f"match ID '{need_id}'",
                    )
                )

    for docname, (first_line, doms) in sorted(domains_by_doc.items()):
        if len(doms) > 1:
            findings.append(
                (
                    f"docs/{docname}.md",
                    first_line,
                    f"document mixes multiple domains: "
                    f"{', '.join(sorted(doms))}",
                )
            )

    if tasks_dir is not None:
        findings.extend(audit_task_plans(needs, tasks_dir))

    return sorted(findings)


def main(argv: list[str] | None = None) -> int:
    """CLI entry point returning 0 (clean), 1 (findings), or 2 (error)."""
    parser = argparse.ArgumentParser(
        description="Audit exported Sphinx-Needs needs.json."
    )
    parser.add_argument(
        "--needs-json",
        required=True,
        help="Path to build/docs/needs/needs.json.",
    )
    parser.add_argument(
        "--tasks-dir",
        default=str(REPO_ROOT / "docs" / "records" / "tasks"),
        help="Path to optional docs/records/tasks directory.",
    )
    args = parser.parse_args(argv)
    needs_path = Path(args.needs_json)
    if not needs_path.is_file():
        print(f"error: needs.json not found: {needs_path}", file=sys.stderr)
        return 2
    try:
        needs = _load_needs_map(needs_path)
    except (OSError, json.JSONDecodeError, ValueError) as exc:
        print(f"error: failed to read {needs_path}: {exc}", file=sys.stderr)
        return 2

    findings = audit_needs(needs, tasks_dir=Path(args.tasks_dir))
    for file_path, line_no, msg in findings:
        print(f"{file_path}:{line_no}: {msg}")
    return 1 if findings else 0


if __name__ == "__main__":
    raise SystemExit(main())
