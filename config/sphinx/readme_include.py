##
# @file     readme_include.py
# @brief    Sphinx extension to include README.md on index and render Mermaid
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Include the repository README.md at the top of `docs/index.md`."""

# need:: COMP_DOCS_0002

from __future__ import annotations

import fnmatch
import html
import re
from pathlib import Path
from typing import Any

from docutils import nodes
from docutils.parsers.rst import Directive
from needs_model import CONFIG, REPO_ROOT
from sphinx.application import Sphinx

README_MARKER = "<!-- include-root-readme -->"
_FENCE_RE = re.compile(r"^\s*(`{3,}|~{3,})")
_LINK_RE = re.compile(r"(?<!!)\[([^\]]+)\]\(([^)\s]+)\)")
_EXTERNAL_PREFIXES = ("http://", "https://", "mailto:", "#")
_MERMAID_CDN = "https://cdn.jsdelivr.net/npm/mermaid@11/dist/mermaid.min.js"
_LAYOUT_STYLE = (
    "<style>\n"
    "@media screen and (min-width: 941px) {\n"
    "  body > div.document,\n"
    "  body > div.footer {\n"
    "    width: min(1280px, calc(100% - 40px));\n"
    "  }\n"
    "  body > div.document div.body {\n"
    "    max-width: none;\n"
    "  }\n"
    "}\n"
    "</style>\n"
)
_MERMAID_STYLE = (
    "<style>\n"
    'div.mermaid:not([data-processed="true"]) {\n'
    "  white-space: pre;\n"
    "  font-family: monospace;\n"
    "  font-size: 0.9em;\n"
    "}\n"
    'div.mermaid[data-processed="true"] {\n'
    "  white-space: normal;\n"
    "  overflow-x: auto;\n"
    "  margin: 15px 0;\n"
    "}\n"
    'div.mermaid[data-processed="true"] svg {\n'
    "  display: block;\n"
    "  margin: 0 auto;\n"
    "  cursor: zoom-in;\n"
    "}\n"
    "div.body div.mermaid svg p,\n"
    ".mermaid-lightbox-box svg p {\n"
    "  margin: 0;\n"
    "  line-height: 1.25;\n"
    "}\n"
    ".mermaid-lightbox {\n"
    "  position: fixed;\n"
    "  inset: 0;\n"
    "  z-index: 9999;\n"
    "  display: flex;\n"
    "  align-items: center;\n"
    "  justify-content: center;\n"
    "  padding: 52px 24px 24px 24px;\n"
    "  background: rgba(0, 0, 0, 0.72);\n"
    "  box-sizing: border-box;\n"
    "}\n"
    ".mermaid-lightbox-box {\n"
    "  position: relative;\n"
    "  box-sizing: border-box;\n"
    "  max-width: 94vw;\n"
    "  max-height: 88vh;\n"
    "  overflow: auto;\n"
    "  background: #fff;\n"
    "  border-radius: 6px;\n"
    "  padding: 20px 24px;\n"
    "  box-shadow: 0 12px 36px rgba(0, 0, 0, 0.35);\n"
    "}\n"
    ".mermaid-lightbox-close {\n"
    "  position: fixed;\n"
    "  top: 14px;\n"
    "  right: 20px;\n"
    "  z-index: 10000;\n"
    "  border: 1px solid #ccc;\n"
    "  background: #fff;\n"
    "  color: #333;\n"
    "  border-radius: 4px;\n"
    "  padding: 2px 10px;\n"
    "  font-size: 18px;\n"
    "  line-height: 1.3;\n"
    "  cursor: pointer;\n"
    "}\n"
    ".mermaid-lightbox-box svg {\n"
    "  display: block;\n"
    "  max-width: none;\n"
    "  height: auto;\n"
    "  cursor: default;\n"
    "}\n"
    "</style>\n"
)
_MERMAID_INIT_JS = (
    "window.addEventListener('DOMContentLoaded', function () {\n"
    "  if (window.mermaid) {\n"
    "    window.mermaid.initialize({\n"
    "      startOnLoad: true,\n"
    "      flowchart: { nodeSpacing: 35, rankSpacing: 45, useMaxWidth: true }\n"
    "    });\n"
    "  }\n"
    "  var prevFocus = null;\n"
    "  function closeLightbox() {\n"
    "    var el = document.getElementById('mermaid-lightbox');\n"
    "    if (el) { el.remove(); }\n"
    "    if (prevFocus && prevFocus.focus) {\n"
    "      prevFocus.focus();\n"
    "      prevFocus = null;\n"
    "    }\n"
    "  }\n"
    "  function namespaceSvgIds(root, pfx) {\n"
    "    var idSet = {};\n"
    "    var count = 0;\n"
    "    if (root.id) {\n"
    "      idSet[root.id] = true;\n"
    "      root.id = pfx + root.id;\n"
    "      count += 1;\n"
    "    }\n"
    "    root.querySelectorAll('[id]').forEach(function (n) {\n"
    "      idSet[n.id] = true;\n"
    "      n.id = pfx + n.id;\n"
    "      count += 1;\n"
    "    });\n"
    "    if (!count) { return; }\n"
    "    var cssRe = /#([A-Za-z_][A-Za-z0-9_:-]*)/g;\n"
    "    root.querySelectorAll('style').forEach(function (st) {\n"
    "      st.textContent = st.textContent.replace(cssRe, function (m, id) {\n"
    "        return idSet[id] ? '#' + pfx + id : m;\n"
    "      });\n"
    "    });\n"
    "    var refRe = /(url\\(#|#)([A-Za-z_][A-Za-z0-9_:-]*)/g;\n"
    "    root.querySelectorAll('*').forEach(function (el) {\n"
    "      Array.prototype.forEach.call(el.attributes, function (a) {\n"
    "        if (a.value.indexOf('#') === -1) { return; }\n"
    "        var nv = a.value.replace(refRe, function (m, lead, id) {\n"
    "          return idSet[id] ? lead + pfx + id : m;\n"
    "        });\n"
    "        if (nv !== a.value) { el.setAttribute(a.name, nv); }\n"
    "      });\n"
    "    });\n"
    "  }\n"
    "  document.addEventListener('keydown', function (ev) {\n"
    "    if (ev.key === 'Escape') { closeLightbox(); }\n"
    "  });\n"
    "  document.addEventListener('click', function (ev) {\n"
    "    var target = ev.target;\n"
    "    if (!target || !target.closest) { return; }\n"
    "    if (target.closest('a')) { return; }\n"
    "    var sel = 'div.mermaid[data-processed=\"true\"] svg';\n"
    "    var svg = target.closest(sel);\n"
    "    if (!svg || target.closest('.mermaid-lightbox')) { return; }\n"
    "    closeLightbox();\n"
    "    prevFocus = document.activeElement;\n"
    "    var overlay = document.createElement('div');\n"
    "    overlay.id = 'mermaid-lightbox';\n"
    "    overlay.className = 'mermaid-lightbox';\n"
    "    overlay.setAttribute('role', 'dialog');\n"
    "    overlay.setAttribute('aria-modal', 'true');\n"
    "    overlay.setAttribute('aria-label', 'Expanded Mermaid diagram');\n"
    "    var box = document.createElement('div');\n"
    "    box.className = 'mermaid-lightbox-box';\n"
    "    var btn = document.createElement('button');\n"
    "    btn.type = 'button';\n"
    "    btn.className = 'mermaid-lightbox-close';\n"
    "    btn.setAttribute('aria-label', 'Close expanded diagram');\n"
    "    btn.textContent = '\\u00d7';\n"
    "    btn.addEventListener('click', closeLightbox);\n"
    "    var clone = svg.cloneNode(true);\n"
    "    namespaceSvgIds(clone, 'mlb-');\n"
    "    var vb = clone.getAttribute('viewBox');\n"
    "    if (vb) {\n"
    "      var parts = vb.trim().split(/[\\s,]+/);\n"
    "      var vbW = parseFloat(parts[2]);\n"
    "      if (vbW > 0) { clone.style.width = vbW + 'px'; }\n"
    "    }\n"
    "    clone.style.maxWidth = 'none';\n"
    "    box.appendChild(clone);\n"
    "    overlay.appendChild(btn);\n"
    "    overlay.appendChild(box);\n"
    "    overlay.addEventListener('click', function (e) {\n"
    "      if (e.target === overlay) { closeLightbox(); }\n"
    "    });\n"
    "    document.body.appendChild(overlay);\n"
    "    btn.focus();\n"
    "  });\n"
    "});"
)


def _is_excluded(rel_posix: str, exclude_patterns: list[str]) -> bool:
    parts = Path(rel_posix).parts
    for pat in exclude_patterns:
        clean = pat.rstrip("/")
        if fnmatch.fnmatch(rel_posix, clean):
            return True
        if parts and parts[0] == clean:
            return True
    return False


def _split_fenced_chunks(text: str) -> list[tuple[bool, str]]:
    """Split Markdown into `(is_code, chunk)` segments across code fences."""
    chunks: list[tuple[bool, str]] = []
    buf: list[str] = []
    in_fence = False
    fence_char = ""
    fence_len = 0

    for line in text.splitlines(keepends=True):
        m = _FENCE_RE.match(line)
        if not in_fence:
            if m:
                if buf:
                    chunks.append((False, "".join(buf)))
                    buf = []
                token = m.group(1)
                in_fence = True
                fence_char = token[0]
                fence_len = len(token)
                buf.append(line)
            else:
                buf.append(line)
        else:
            buf.append(line)
            if (
                m
                and m.group(1)[0] == fence_char
                and len(m.group(1)) >= fence_len
                and line.strip() == m.group(1)
            ):
                chunks.append((True, "".join(buf)))
                buf = []
                in_fence = False
                fence_char = ""
                fence_len = 0

    if buf:
        chunks.append((in_fence, "".join(buf)))
    return chunks


def rewrite_readme_for_docs(
    text: str,
    repo_root: Path,
    docs_dir: Path,
    exclude_patterns: list[str],
    repo_url: str = "",
) -> str:
    """Rewrite root-relative links in `README.md` for inclusion in `docs/`."""
    repo_resolved = repo_root.resolve()
    docs_resolved = docs_dir.resolve()
    base_url = repo_url.rstrip("/")

    def _replace_link(match: re.Match[str]) -> str:
        label = match.group(1)
        target = match.group(2)
        if target.startswith(_EXTERNAL_PREFIXES):
            return match.group(0)

        path_part, _, frag = target.partition("#")
        rel = path_part.removeprefix("./")
        candidate = (repo_resolved / rel).resolve()

        try:
            rel_to_docs = candidate.relative_to(docs_resolved)
        except ValueError:
            rel_to_docs = None

        if (
            rel_to_docs is not None
            and candidate.is_file()
            and candidate.suffix == ".md"
            and not _is_excluded(rel_to_docs.as_posix(), exclude_patterns)
        ):
            posix_rel = rel_to_docs.as_posix()
            if posix_rel == "index.md" and not frag:
                return f"[{label}](#traceability-documents)"
            suffix = f"#{frag}" if frag else ""
            return f"[{label}]({posix_rel}{suffix})"

        if base_url:
            kind = "tree" if candidate.is_dir() else "blob"
            suffix = f"#{frag}" if frag else ""
            return f"[{label}]({base_url}/{kind}/main/{rel}{suffix})"

        clean_label = " ".join(label.split())
        if clean_label in (rel, path_part):
            return f"`{rel}`"
        return f"{label} (`{rel}`)"

    out: list[str] = []
    for is_code, chunk in _split_fenced_chunks(text):
        if is_code:
            out.append(chunk)
        else:
            out.append(_LINK_RE.sub(_replace_link, chunk))
    return "".join(out)


class MermaidDirective(Directive):
    """Render fenced Mermaid diagrams for HTML with plain-text fallback."""

    has_content = True

    def run(self) -> list[nodes.Node]:
        code = "\n".join(self.content)
        escaped = html.escape(code, quote=False)
        raw_html = f'<div class="mermaid">\n{escaped}\n</div>\n'
        return [nodes.raw("", raw_html, format="html")]


def _inject_layout_css(
    app: Sphinx,
    pagename: str,
    templatename: str,
    context: dict[str, Any],
    doctree: Any,
) -> None:
    """Widen Alabaster page container fluidly above its 940px breakpoint."""
    del app, pagename, templatename, doctree
    existing = str(context.get("metatags") or "")
    context["metatags"] = existing + _LAYOUT_STYLE


def _inject_mermaid_css(
    app: Sphinx,
    pagename: str,
    templatename: str,
    context: dict[str, Any],
    doctree: Any,
) -> None:
    """Inject Mermaid container CSS so Alabaster theme rules do not clip SVG."""
    del app, pagename, templatename, doctree
    body = str(context.get("body", ""))
    if 'class="mermaid"' in body:
        existing = str(context.get("metatags") or "")
        context["metatags"] = existing + _MERMAID_STYLE


def _inject_root_readme(
    app: Sphinx, docname: str, source: list[str]
) -> None:
    """Substitute the marker in `docs/index.md` with rewritten `README.md`."""
    if docname != "index" or README_MARKER not in source[0]:
        return

    readme_path = REPO_ROOT / "README.md"
    if not readme_path.is_file():
        return

    app.env.note_dependency(str(readme_path))
    raw_readme = readme_path.read_text(encoding="utf-8")
    repo_url = str(CONFIG["project"].get("repo_url", ""))
    rewritten = rewrite_readme_for_docs(
        raw_readme,
        repo_root=REPO_ROOT,
        docs_dir=Path(app.srcdir),
        exclude_patterns=list(app.config.exclude_patterns),
        repo_url=repo_url,
    )
    source[0] = source[0].replace(README_MARKER, rewritten.rstrip(), 1)


def setup(app: Sphinx) -> dict[str, Any]:
    """Register README inclusion on `index` and Mermaid HTML rendering."""
    app.add_directive("mermaid", MermaidDirective)
    app.connect("source-read", _inject_root_readme)
    app.connect("html-page-context", _inject_layout_css)
    app.connect("html-page-context", _inject_mermaid_css)
    app.add_js_file(_MERMAID_CDN, loading_method="defer")
    app.add_js_file(None, body=_MERMAID_INIT_JS)
    return {
        "version": "1.0.0",
        "parallel_read_safe": True,
        "parallel_write_safe": True,
    }
