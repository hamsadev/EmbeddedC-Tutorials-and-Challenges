"""MkDocs hooks for RTL GitHub Alerts, excluded source links, and Godbolt/Wokwi embeds."""

from __future__ import annotations

import html
import json
import re
from pathlib import Path

REPO_BLOB_BASE = "https://github.com/hamsadev/EmbeddedC-Tutorials-and-Challenges/blob/main"
CODESPACES_URL = "https://codespaces.new/hamsadev/EmbeddedC-Tutorials-and-Challenges"
ROOT = Path(__file__).resolve().parent.parent

ALERT_MAP = {
    "CAUTION": ("danger", "هشدار مهم"),
    "WARNING": ("warning", "نکته احتیاطی"),
    "IMPORTANT": ("info", "نکته کلیدی"),
    "TIP": ("tip", "پیشنهاد"),
    "NOTE": ("note", "یادداشت"),
}

ALERT_RE = re.compile(
    r"(?m)^>\s*\[!(CAUTION|WARNING|IMPORTANT|TIP|NOTE)\]\s*\r?\n((?:>.*\r?\n?)*)"
)
REL_LINK_RE = re.compile(r"\[([^\]]+)\]\(((?:\./|\.\./)[^)]+)\)")
GODBOLT_LINE_RE = re.compile(
    r"(?m)^-\s*\[([^\]]+)\]\((https://godbolt\.org/[^\s)]+)\)\s*$"
)
WOKWI_DIAGRAM_RE = re.compile(
    r"\(\./(avr/(wokwi_[a-zA-Z0-9_]+)/diagram\.json)\)"
)

EXCLUDED_EXTENSIONS = (".c", ".h", ".toml", ".json")
STANDALONE_DIR_DIV_RE = re.compile(r'^\s*(?:<div dir="(?:rtl|ltr)">|</div>)\s*$')


def _strip_github_dir_wrappers(markdown: str) -> str:
    """Remove standalone GFM <div dir=...> wrappers outside code fences for Python-Markdown."""
    out_lines: list[str] = []
    in_fence = False
    for line in markdown.splitlines():
        stripped = line.lstrip()
        if stripped.startswith("```"):
            in_fence = not in_fence
            out_lines.append(line)
            continue
        if not in_fence and STANDALONE_DIR_DIV_RE.match(line):
            continue
        out_lines.append(line)
    return "\n".join(out_lines) + ("\n" if markdown.endswith("\n") else "")


def _convert_github_alerts(markdown: str) -> str:
    def _replace(match: re.Match[str]) -> str:
        kind, body = match.groups()
        admonition_type, default_title = ALERT_MAP[kind]
        lines = []
        for raw_line in body.splitlines():
            stripped = re.sub(r"^>\s?", "", raw_line)
            lines.append(f"    {stripped}" if stripped else "")
        indented = "\n".join(lines).rstrip()
        return f'!!! {admonition_type} "{default_title}"\n\n{indented}\n'

    return ALERT_RE.sub(_replace, markdown)


def _rewrite_excluded_links(markdown: str, page_dir_rel: str) -> str:
    def _replace(match: re.Match[str]) -> str:
        label, target = match.groups()
        clean_target = target.split("#")[0]
        if clean_target.endswith(EXCLUDED_EXTENSIONS):
            rel_path = clean_target.lstrip("./")
            full_path = f"{page_dir_rel}/{rel_path}" if page_dir_rel else rel_path
            return f"[{label}]({REPO_BLOB_BASE}/{full_path})"
        return match.group(0)

    return REL_LINK_RE.sub(_replace, markdown)


def _inject_godbolt_embeds(markdown: str) -> str:
    def _replace(match: re.Match[str]) -> str:
        label, url = match.groups()
        safe_url = html.escape(url, quote=True)
        safe_label = html.escape(label)
        return (
            f"- [{label}]({url})\n\n"
            f'<div dir="ltr" class="embed-box">\n'
            f'  <div class="embed-box__header">\n'
            f'    <span>Godbolt Compiler Explorer (x86-64 vs AVR)</span>\n'
            f'    <div class="embed-box__actions">\n'
            f'      <a class="embed-box__btn" href="{safe_url}" target="_blank" rel="noopener">Open Fullscreen</a>\n'
            f'    </div>\n'
            f'  </div>\n'
            f'  <iframe class="embed-frame" src="{safe_url}" loading="lazy" title="{safe_label}"></iframe>\n'
            f'</div>\n'
        )

    return GODBOLT_LINE_RE.sub(_replace, markdown)


def _render_wokwi_card(page_dir: Path, page_dir_rel: str, diagram_rel: str, project_name: str) -> str:
    diagram_path = page_dir / diagram_rel
    if not diagram_path.is_file():
        return ""
    data = json.loads(diagram_path.read_text(encoding="utf-8"))
    parts = data.get("parts", [])
    connections = data.get("connections", [])

    part_badges = "".join(
        f'<span class="wokwi-chip">{html.escape(p.get("id", ""))}: {html.escape(p.get("type", ""))}</span>'
        for p in parts
    )
    conn_lines = "\n".join(
        f"  {c[0]}  --->  {c[1]}" + (f" ({c[2]})" if len(c) > 2 and c[2] else "")
        for c in connections
        if len(c) >= 2
    )
    diagram_url = f"{REPO_BLOB_BASE}/{page_dir_rel}/{diagram_rel}"
    return (
        f'<div dir="ltr" class="embed-box">\n'
        f'  <div class="embed-box__header">\n'
        f'    <span>Wokwi AVR Project: {html.escape(project_name)} (ATmega328P)</span>\n'
        f'    <div class="embed-box__actions">\n'
        f'      <a class="embed-box__btn" href="{diagram_url}" target="_blank" rel="noopener">diagram.json</a>\n'
        f'      <a class="embed-box__btn" href="{CODESPACES_URL}" target="_blank" rel="noopener">Run in Codespaces (Wokwi)</a>\n'
        f'    </div>\n'
        f'  </div>\n'
        f'  <div class="wokwi-wiring">\n'
        f'    <div class="wokwi-wiring__parts">{part_badges}</div>\n'
        f'    <pre><code>{html.escape(conn_lines)}</code></pre>\n'
        f'  </div>\n'
        f'</div>\n'
    )


def _inject_wokwi_cards(markdown: str, page_dir: Path, page_dir_rel: str) -> str:
    matches = list(WOKWI_DIAGRAM_RE.finditer(markdown))
    if not matches:
        return markdown

    seen: set[str] = set()
    cards: list[str] = []
    for m in matches:
        diagram_rel, project_name = m.groups()
        if diagram_rel in seen:
            continue
        seen.add(diagram_rel)
        card = _render_wokwi_card(page_dir, page_dir_rel, diagram_rel, project_name)
        if card:
            cards.append(card)

    if not cards:
        return markdown

    last_match = matches[-1]
    line_end = markdown.find("\n", last_match.end())
    insert_at = len(markdown) if line_end == -1 else line_end + 1
    return markdown[:insert_at] + "\n" + "\n".join(cards) + "\n" + markdown[insert_at:]


def on_page_markdown(markdown: str, page, config, files) -> str:  # noqa: ARG001
    src_path = Path(page.file.src_path)
    page_dir = ROOT / src_path.parent
    page_dir_rel = "" if str(src_path.parent) == "." else src_path.parent.as_posix()

    updated = _strip_github_dir_wrappers(markdown)
    updated = _convert_github_alerts(updated)
    updated = _inject_wokwi_cards(updated, page_dir, page_dir_rel)
    updated = _rewrite_excluded_links(updated, page_dir_rel)
    updated = _inject_godbolt_embeds(updated)
    return updated
