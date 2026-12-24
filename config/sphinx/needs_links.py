##
# @file     needs_links.py
# @brief    Sphinx extension exporting stable need ID page and anchor links
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Export a stable `needs-links.json` mapping from Sphinx-Needs items."""

# need:: COMP_DOCS_0007

from __future__ import annotations

import json
from pathlib import Path
from typing import Any, Callable


def build_needs_links(
    needs_view: dict[str, Any],
    *,
    base_url: str = "",
    uri_resolver: Callable[[str], str] | None = None,
) -> dict[str, dict[str, str]]:
    """Return a sorted mapping of need ID to page URL and anchor."""
    links: dict[str, dict[str, str]] = {}
    for need_id in sorted(needs_view):
        need = needs_view[need_id] or {}
        docname = str(need.get("docname", ""))
        if uri_resolver is not None and docname:
            page = uri_resolver(docname)
        else:
            page = f"{docname}.html" if docname else ""
        if base_url and page:
            page_url = f"{base_url.rstrip('/')}/{page.lstrip('/')}"
        else:
            page_url = page
        links[need_id] = {
            "page_url": page_url,
            "anchor": need_id,
        }
    return links


def _add_config_value(
    app: Any, name: str, default: Any, rebuild: str = "env"
) -> None:
    if name not in app.config.values:
        app.add_config_value(name, default, rebuild)


def _export_on_build_finished(
    app: Any, exception: Exception | None
) -> None:
    if exception is not None or getattr(app, "statuscode", 0) != 0:
        return
    if getattr(app, "_needs_links_export_done", False):
        return
    app._needs_links_export_done = True  # type: ignore[attr-defined]

    from sphinx_needs.data import SphinxNeedsData

    needs_view = SphinxNeedsData(app.env).get_needs_view()
    builder = app.builder

    def resolve_uri(docname: str) -> str:
        getter = getattr(builder, "get_target_uri", None)
        if callable(getter):
            uri = getter(docname)
            if uri:
                return str(uri)
        return f"{docname}.html"

    links = build_needs_links(
        dict(needs_view),
        base_url=app.config.docs_external_base_url,
        uri_resolver=resolve_uri,
    )
    configured = app.config.needs_links_file
    if configured:
        output = Path(configured)
    else:
        outdir = Path(app.outdir)
        if builder.name == "needs" or outdir.name == "needs":
            output = outdir / "needs-links.json"
        else:
            output = outdir.parent / "needs" / "needs-links.json"
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(
        json.dumps(links, indent=2, sort_keys=True) + "\n",
        encoding="utf-8",
    )


def setup(app: Any) -> dict[str, Any]:
    """Register needs-link configuration and the build-finished hook."""
    _add_config_value(app, "needs_links_file", "")
    _add_config_value(app, "docs_external_base_url", "")
    app.connect("build-finished", _export_on_build_finished)
    return {
        "version": "1.0.0",
        "parallel_read_safe": True,
        "parallel_write_safe": True,
    }
