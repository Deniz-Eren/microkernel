##
# @file     test_check_needs_audit.py
# @brief    Unit tests for check_needs_audit.py model validation rules
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Unit tests for `tools/traceability/check_needs_audit.py`."""

# need:: VER_DOCS_0002 VER_DOCS_0010

from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "traceability"))

from check_needs_audit import audit_needs, audit_task_plans  # noqa: E402


def _make_valid_model() -> dict[str, dict[str, object]]:
    return {
        "BDR_0002": {
            "type": "bdr",
            "status": "accepted",
            "docname": "10-product/bdr/BDR_0002",
            "lineno": 5,
            "tags": [],
            "drives": ["SYS_PROC_0001"],
        },
        "SYS_PROC_0001": {
            "type": "sys",
            "status": "active",
            "docname": "20-system/proc",
            "lineno": 5,
            "tags": [],
            "drives_back": ["BDR_0002"],
            "derives_back": ["SWR_PROC_0001"],
            "verifies_back": ["VER_PROC_0001"],
        },
        "SWR_PROC_0001": {
            "type": "swr",
            "status": "active",
            "docname": "20-system/proc",
            "lineno": 15,
            "tags": [],
            "derives": ["SYS_PROC_0001"],
            "verifies_back": ["VER_PROC_0002"],
        },
        "VER_PROC_0001": {
            "type": "ver",
            "status": "active",
            "docname": "60-verification/proc",
            "lineno": 5,
            "tags": ["integration"],
            "verifies": ["SYS_PROC_0001"],
        },
        "VER_PROC_0002": {
            "type": "ver",
            "status": "active",
            "docname": "60-verification/proc",
            "lineno": 15,
            "tags": ["unit"],
            "verifies": ["SWR_PROC_0001"],
        },
    }


class CheckNeedsAuditTests(unittest.TestCase):
    """Tests for `audit_needs` traceability checks."""

    def test_valid_chain_passes(self) -> None:
        self.assertEqual(audit_needs(_make_valid_model()), [])

    def test_disallowed_satisfies_between_requirements_fails(self) -> None:
        model = _make_valid_model()
        model["SWR_PROC_0001"]["satisfies"] = ["SYS_PROC_0001"]
        model["SYS_PROC_0001"]["satisfies_back"] = ["SWR_PROC_0001"]
        findings = audit_needs(model)
        self.assertTrue(
            any("disallowed satisfies" in m for _, _, m in findings)
        )

    def test_verifies_to_component_fails(self) -> None:
        model = _make_valid_model()
        model["COMP_PROC_0001"] = {
            "type": "comp",
            "status": "active",
            "docname": "50-components/proc",
            "lineno": 5,
            "tags": [],
            "satisfies": ["SWR_PROC_0001"],
            "verifies_back": ["VER_PROC_0002"],
        }
        model["SWR_PROC_0001"]["satisfies_back"] = ["COMP_PROC_0001"]
        model["VER_PROC_0002"]["verifies"] = [
            "SWR_PROC_0001",
            "COMP_PROC_0001",
        ]
        findings = audit_needs(model)
        self.assertTrue(any("disallowed verifies" in m for _, _, m in findings))

    def test_wrong_domain_filename_fails(self) -> None:
        model = _make_valid_model()
        model["SYS_PROC_0001"]["docname"] = "20-system/mem"
        findings = audit_needs(model)
        self.assertTrue(
            any("does not match filename" in m for _, _, m in findings)
        )

    def test_wrong_decision_filename_fails(self) -> None:
        model = _make_valid_model()
        model["BDR_0002"]["docname"] = "10-product/bdr/BDR_9999"
        findings = audit_needs(model)
        self.assertTrue(any("decision filename" in m for _, _, m in findings))

    def test_nested_need_fails_audit(self) -> None:
        model = _make_valid_model()
        model["SWR_PROC_0001"]["parent_need"] = "SYS_PROC_0001"
        findings = audit_needs(model)
        self.assertTrue(
            any("unexpectedly nested" in m for _, _, m in findings)
        )

    def test_task_plans_missing_dir_passes(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            missing = Path(tmp) / "docs" / "records" / "tasks"
            self.assertEqual(
                audit_needs(_make_valid_model(), tasks_dir=missing), []
            )

    def test_task_plan_valid_active_and_archived_pass(self) -> None:
        model = _make_valid_model()
        task_id = "TSK_0001"
        model[task_id] = {
            "type": "task",
            "status": "in_progress",
            "docname": "records/TASKS",
            "lineno": 26,
            "tags": [],
            "traces": ["SWR_PROC_0001"],
        }
        model["SWR_PROC_0001"]["traces_back"] = [task_id]
        with tempfile.TemporaryDirectory() as tmp:
            tasks_dir = Path(tmp) / "docs" / "records" / "tasks"
            tasks_dir.mkdir(parents=True)
            plan = tasks_dir / f"{task_id}.md"
            plan.write_text(
                "---\n"
                f"id: {task_id}\n"
                "status: in_progress\n"
                "created: 2026-12-18\n"
                "updated: 2026-12-18\n"
                "---\n"
                "\n"
                "# Detailed Plan\n"
                "\n"
                "````markdown\n"
                "```{task} Example inside code fence\n"
                "```\n"
                "````\n",
                encoding="utf-8",
            )
            self.assertEqual(audit_needs(model, tasks_dir=tasks_dir), [])

            model[task_id]["status"] = "done"
            model[task_id]["docname"] = "records/HISTORY"
            plan.write_text(
                "---\n"
                f"id: {task_id}\n"
                "status: done\n"
                "created: 2026-12-18\n"
                "updated: 2026-12-19\n"
                "---\n"
                "\n"
                "# Detailed Plan\n",
                encoding="utf-8",
            )
            self.assertEqual(audit_needs(model, tasks_dir=tasks_dir), [])

    def test_task_plan_id_mismatch_and_status_drift_fail(self) -> None:
        model = _make_valid_model()
        task_id = "TSK_0001"
        model[task_id] = {
            "type": "task",
            "status": "done",
            "docname": "records/HISTORY",
            "lineno": 20,
            "tags": [],
            "traces": ["SWR_PROC_0001"],
        }
        model["SWR_PROC_0001"]["traces_back"] = [task_id]
        with tempfile.TemporaryDirectory() as tmp:
            tasks_dir = Path(tmp) / "docs" / "records" / "tasks"
            tasks_dir.mkdir(parents=True)
            plan = tasks_dir / f"{task_id}.md"
            plan.write_text(
                "---\n"
                f"id: {task_id}\n"
                "status: open\n"
                "created: 2026-12-18\n"
                "updated: 2026-12-18\n"
                "---\n",
                encoding="utf-8",
            )
            findings = audit_task_plans(model, tasks_dir, repo_root=Path(tmp))
            self.assertTrue(
                any(
                    "does not match canonical task status" in m
                    for _, _, m in findings
                )
            )

            plan.write_text(
                "---\n"
                "id: TSK_9999\n"
                "status: done\n"
                "created: 2026-12-18\n"
                "updated: 2026-12-18\n"
                "---\n",
                encoding="utf-8",
            )
            findings = audit_task_plans(model, tasks_dir, repo_root=Path(tmp))
            self.assertTrue(
                any("does not match filename" in m for _, _, m in findings)
            )
            self.assertTrue(
                any("no canonical task entry" in m for _, _, m in findings)
            )

    def test_task_plan_invalid_format_dates_and_duplicate_directive_fail(
        self,
    ) -> None:
        model = _make_valid_model()
        task_id = "TSK_0001"
        model[task_id] = {
            "type": "task",
            "status": "open",
            "docname": "records/TASKS",
            "lineno": 26,
            "tags": [],
            "traces": ["SWR_PROC_0001"],
        }
        model["SWR_PROC_0001"]["traces_back"] = [task_id]
        with tempfile.TemporaryDirectory() as tmp:
            tasks_dir = Path(tmp) / "docs" / "records" / "tasks"
            tasks_dir.mkdir(parents=True)
            (tasks_dir / "bad_name.md").write_text(
                "# No frontmatter\n", encoding="utf-8"
            )
            (tasks_dir / f"{task_id}.md").write_text(
                "---\n"
                f"id: {task_id}\n"
                "status: active\n"
                "created: 2026-02-30\n"
                "updated: 18-12-2026\n"
                "---\n"
                "\n"
                "```{task} Duplicate directive\n"
                f":id: {task_id}\n"
                ":status: open\n"
                "```\n",
                encoding="utf-8",
            )
            findings = audit_task_plans(model, tasks_dir, repo_root=Path(tmp))
            msgs = [m for _, _, m in findings]
            self.assertTrue(any("configured TSK_ ID format" in m for m in msgs))
            self.assertTrue(any("missing YAML frontmatter" in m for m in msgs))
            self.assertTrue(any("invalid planning status" in m for m in msgs))
            self.assertTrue(any("invalid ISO date" in m for m in msgs))
            self.assertTrue(
                any("duplicate {task} directives" in m for m in msgs)
            )

    def test_formal_ver_and_external_swr_pass_audit(self) -> None:
        model = _make_valid_model()
        model["SWR_PROC_0001"]["derives_back"] = ["SWR_PROC_0002"]
        model["SWR_PROC_0002"] = {
            "type": "swr",
            "status": "active",
            "docname": "",
            "lineno": 1,
            "tags": [],
            "is_external": True,
            "derives": ["SWR_PROC_0001"],
            "verifies_back": ["VER_PROC_0003"],
        }
        model["VER_PROC_0003"] = {
            "type": "ver",
            "status": "active",
            "docname": "60-verification/proc",
            "lineno": 25,
            "tags": ["formal"],
            "verifies": ["SWR_PROC_0002"],
        }
        self.assertEqual(audit_needs(model), [])


if __name__ == "__main__":
    unittest.main()
