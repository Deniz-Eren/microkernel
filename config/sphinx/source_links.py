##
# @file     source_links.py
# @brief    Sphinx extension rewriting source links to Doxygen HTML pages
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Rewrite Sphinx source links using a Doxygen tagfile link map."""

# need:: COMP_DOCS_0007

from __future__ import annotations

import json
import posixpath
import urllib.parse
from pathlib import Path
from typing import Any


def normalize_source_path(raw: str) -> str:
    """Normalize a repository source path to a POSIX relative path."""
    path = raw.strip().replace("\\", "/")
    if not path:
        return ""
    while path.startswith("./"):
        path = path[2:]
    normalized = posixpath.normpath(path)
    return "" if normalized == "." else normalized


def load_link_map(path: str | Path) -> dict[str, dict[str, Any]]:
    """Load a link map JSON file and return its `files` mapping."""
    if not path:
        return {}
    map_path = Path(path)
    if not map_path.is_file():
        return {}
    data = json.loads(map_path.read_text(encoding="utf-8"))
    if not isinstance(data, dict):
        raise ValueError("link map root must be an object")
    files = data.get("files", data)
    if not isinstance(files, dict):
        raise ValueError("link map 'files' must be an object")
    return files


def _join_url(base: str, relative: str) -> str:
    if base.startswith(("http://", "https://")):
        return f"{base.rstrip('/')}/{relative.lstrip('/')}"
    return posixpath.join(base, relative) if base else relative


def _lookup_entry(
    path: str, files: dict[str, Any]
) -> dict[str, Any] | str | None:
    entry = files.get(path)
    if entry is not None:
        return entry
    matches = [
        value
        for key, value in files.items()
        if path.endswith(f"/{key}") or key.endswith(f"/{path}")
    ]
    if len(matches) == 1:
        return matches[0]
    return None


def resolve_source_link(
    rel_file: str,
    line: int | None,
    link_map: dict[str, Any],
    *,
    relative_link_base: str = "",
    doxygen_external_base_url: str = "",
    docs_external_base_url: str = "",
    from_docname: str = "",
) -> str | None:
    """Resolve one source file and line to a Doxygen HTML link."""
    files = link_map.get("files", link_map)
    if not isinstance(files, dict):
        return None
    path = normalize_source_path(rel_file)
    entry = _lookup_entry(path, files)
    if entry is None:
        return None
    if isinstance(entry, str):
        page = source = entry
    elif isinstance(entry, dict):
        page = str(entry.get("page", ""))
        source = str(entry.get("source") or page)
    else:
        return None
    if not page and not source:
        return None

    use_source = bool(line) and bool(source)
    html_file = source if use_source else (page or source)
    anchor = f"#l{int(line):05d}" if use_source and line else ""
    base = relative_link_base.strip()

    if doxygen_external_base_url:
        url = _join_url(doxygen_external_base_url, html_file)
    elif base.startswith(("http://", "https://")):
        url = _join_url(base, html_file)
    elif docs_external_base_url:
        docs_base = docs_external_base_url.rstrip("/") + "/"
        if base:
            prefix = urllib.parse.urljoin(docs_base, base + "/")
        else:
            prefix = docs_base
        url = _join_url(prefix, html_file)
    else:
        depth = (
            max(len(Path(from_docname).parts) - 1, 0) if from_docname else 0
        )
        parts = [".."] * depth
        if base.startswith("/"):
            url = posixpath.join(base, html_file)
        else:
            if base:
                parts.append(base)
            parts.append(html_file)
            url = posixpath.normpath(posixpath.join(*parts))
    return f"{url}{anchor}"


def rewrite_doctree_source_links(
    doctree: Any,
    link_map: dict[str, Any],
    *,
    relative_link_base: str = "",
    doxygen_external_base_url: str = "",
    docs_external_base_url: str = "",
    from_docname: str = "",
) -> int:
    """Rewrite source link nodes in `doctree` and return the count."""
    from docutils import nodes

    targets = [
        node
        for node in doctree.findall()
        if hasattr(node, "get") and node.get("source_file")
    ]
    rewritten = 0
    for node in targets:
        rel_file = str(node.get("source_file", ""))
        raw_line = node.get("source_line", 0)
        line = int(raw_line) if raw_line else 0
        uri = resolve_source_link(
            rel_file,
            line,
            link_map,
            relative_link_base=relative_link_base,
            doxygen_external_base_url=doxygen_external_base_url,
            docs_external_base_url=docs_external_base_url,
            from_docname=from_docname,
        )
        if not uri:
            continue
        if isinstance(node, nodes.reference):
            node["refuri"] = uri
            rewritten += 1
            continue
        parent = getattr(node, "parent", None)
        if parent is None:
            continue
        ref = nodes.reference(
            "", node.astext(), refuri=uri, classes=["source-link"]
        )
        ref["source_file"] = rel_file
        ref["source_line"] = line
        for idx, child in enumerate(parent.children):
            if child is node:
                parent.children[idx] = ref
                ref.parent = parent
                rewritten += 1
                break
    return rewritten


def _add_config_value(
    app: Any, name: str, default: Any, rebuild: str = "env"
) -> None:
    if name not in app.config.values:
        app.add_config_value(name, default, rebuild)


def _rewrite_on_doctree_resolved(
    app: Any, doctree: Any, docname: str
) -> None:
    if getattr(app.builder, "format", "") != "html":
        return
    map_path = app.config.source_links_file
    if not map_path:
        map_path = Path(app.outdir).parent / "doxygen-links.json"
    try:
        link_map = load_link_map(map_path)
    except (OSError, ValueError) as exc:
        from sphinx.util import logging

        logging.getLogger(__name__).warning(
            "source_links: cannot read link map %s: %s", map_path, exc
        )
        return
    if not link_map:
        return
    rewrite_doctree_source_links(
        doctree,
        link_map,
        relative_link_base=app.config.doxygen_relative_link_base,
        doxygen_external_base_url=app.config.doxygen_external_base_url,
        docs_external_base_url=app.config.docs_external_base_url,
        from_docname=docname,
    )


def setup(app: Any) -> dict[str, Any]:
    """Register source-link configuration and the doctree-resolved hook."""
    _add_config_value(app, "source_links_file", "")
    _add_config_value(app, "doxygen_relative_link_base", "")
    _add_config_value(app, "doxygen_external_base_url", "")
    _add_config_value(app, "docs_external_base_url", "")
    app.connect("doctree-resolved", _rewrite_on_doctree_resolved)
    return {
        "version": "1.0.0",
        "parallel_read_safe": True,
        "parallel_write_safe": True,
    }
