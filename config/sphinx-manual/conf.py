##
# @file     conf.py
# @brief    Standalone Sphinx configuration for the exportable user manual
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Standalone Sphinx configuration for exporting `docs/manual/` via CPack."""

from __future__ import annotations

import sys
from pathlib import Path

SPHINX_EXT_DIR = Path(__file__).resolve().parent.parent / "sphinx"
if str(SPHINX_EXT_DIR) not in sys.path:
    sys.path.insert(0, str(SPHINX_EXT_DIR))

project = "microkernel"
html_title = "Microkernel Manual"

extensions = [
    "myst_parser",
    "readme_include",
]

myst_enable_extensions = ["colon_fence"]
myst_fence_as_directive = ["mermaid"]
myst_heading_anchors = 2

exclude_patterns = [
    "_build",
    "Thumbs.db",
    ".DS_Store",
]

html_theme = "alabaster"
