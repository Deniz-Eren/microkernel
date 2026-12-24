##
# @file     test_doxygen_tagfile.py
# @brief    Unit tests for Doxygen tagfile parsing and link-map export
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Unit tests for `tools/traceability/doxygen_tagfile_to_links.py`."""

# need:: VER_DOCS_0012


from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "traceability"))

from doxygen_tagfile_to_links import (  # noqa: E402
    convert_tagfile,
    normalize_source_path,
    parse_tagfile,
)

SAMPLE_TAGFILE = """\
<?xml version='1.0' encoding='UTF-8' standalone='no'?>
<tagfile>
  <compound kind="file">
    <name>monitor.c</name>
    <path>src/power</path>
    <filename>monitor_8c.html</filename>
    <file id="1"/>
    <member kind="function">
      <name>monitor_sample</name>
      <anchorfile>monitor_8c.html</anchorfile>
      <anchor>a123456789</anchor>
      <arglist>(void)</arglist>
    </member>
  </compound>
  <compound kind="file">
    <name>app.py</name>
    <path>tools</path>
    <filename>app_8py.html</filename>
  </compound>
  <compound kind="class">
    <name>Monitor</name>
    <filename>classMonitor.html</filename>
  </compound>
</tagfile>
"""


class DoxygenTagfileTests(unittest.TestCase):
    """Tests for Doxygen tagfile parsing and conversion."""

    def test_normalize_source_path(self) -> None:
        self.assertEqual(
            normalize_source_path(".\\src\\power\\monitor.c"),
            "src/power/monitor.c",
        )
        self.assertEqual(normalize_source_path("./src/./a.c"), "src/a.c")
        self.assertEqual(normalize_source_path("."), "")

    def test_parse_tagfile_maps_files_and_members(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            tagfile = Path(tmp) / "doxygen.tag"
            tagfile.write_text(SAMPLE_TAGFILE, encoding="utf-8")
            data = parse_tagfile(tagfile)

        self.assertEqual(data["schema_version"], 1)
        self.assertIn("src/power/monitor.c", data["files"])
        self.assertIn("monitor.c", data["files"])
        self.assertNotIn("Monitor", data["files"])
        entry = data["files"]["src/power/monitor.c"]
        self.assertEqual(entry["page"], "monitor_8c.html")
        self.assertEqual(entry["source"], "monitor_8c_source.html")
        self.assertEqual(
            entry["members"]["monitor_sample"],
            "monitor_8c.html#a123456789",
        )
        self.assertIn("tools/app.py", data["files"])
        self.assertEqual(
            data["files"]["tools/app.py"]["source"], "app_8py_source.html"
        )

    def test_convert_tagfile_writes_sorted_json(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            tagfile = Path(tmp) / "doxygen.tag"
            output = Path(tmp) / "out" / "links.json"
            tagfile.write_text(SAMPLE_TAGFILE, encoding="utf-8")
            convert_tagfile(tagfile, output)
            raw = output.read_text(encoding="utf-8")
        data = json.loads(raw)
        self.assertEqual(
            list(data["files"].keys()), sorted(data["files"].keys())
        )
        self.assertTrue(raw.endswith("\n"))


if __name__ == "__main__":
    unittest.main()
