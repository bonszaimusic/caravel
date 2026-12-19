#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""Put the verified current site at the default Caravel URLs, the 1.x site in its archive, and keep old URLs working.

Inputs are already verified by dual_site.py. This module only copies/rewrites
static site CONTENT. It never rebuilds firmware, flashes an FM-1 or deploys.
"""
from pathlib import Path
from urllib.parse import quote
import html
import json
import re
import shutil

BASE = "/caravel/"
ORIGIN = "https://bonszaimusic.github.io" + BASE
NAMESPACES = frozenset(("classic", "0.13", "v1", "versions", "versions.json"))
# The 0.x generation (Classic) left the site (owner 2026-12-19). Its URLs in videos and forums lead to the page that
# replaced them; everything else of it is gone.
_SECTIONS = ("", "emulator/", "webapp/installer/", "webapp/editor/", "tutorials/")
RETIRED = {
    **{f"{old}/{section}": section for old in ("classic", "0.13") for section in _SECTIONS},
    "changelog/": "tutorials/release-notes/", "performance/": "", "sounds/": "manual/",
    "tutorials/drone/": "manual/drone/", "tutorials/ensemble/": "manual/ensemble/", "tutorials/hades/": "manual/hades/",
    "tutorials/sem/": "manual/sem/", "tutorials/harmony/": "manual/sel/", "tutorials/home/": "manual/workflow/",
    "tutorials/stasis/": "manual/fx/",
}


def _archive_url(rel: Path, archive: str) -> str:
    parts = rel.parts
    # Directory-indexed URLs keep their familiar trailing slash.
    if parts[-1] == "index.html":
        parts = parts[:-1]
    return BASE + archive + "/" + "/".join(quote(part, safe="") for part in parts) + ("/" if parts else "")


def redirect_html(target: str, label: str) -> str:
    """A same-origin, static Pages redirect preserving queries and fragments."""
    uri = json.dumps(target).replace("<", "\\u003c")
    safe = html.escape(target, quote=True)
    return ("<!doctype html>\n<meta charset=\"utf-8\">\n"
            '<meta name="robots" content="noindex">\n'
            f'<meta http-equiv="refresh" content="0;url={safe}">\n'
            f'<script>location.replace({uri}+location.search+location.hash)</script>\n'
            f'<p>Moved to <a href="{safe}">{html.escape(label)}</a>.</p>\n')


def preserve_old_root_urls(old: Path, stage: Path, archive: str, label: str,
                           copy_prefixes: tuple | None = None) -> tuple[int, int]:
    """Keep non-colliding old downloads, redirect old-only HTML deep links.

    A path shared by both generations MUST use the current version at root.
    The explicit archive path (/v1/) always serves the original.
    """
    files = redirects = 0
    for src in old.rglob("*"):
        if not src.is_file():
            continue
        rel = src.relative_to(old)
        if rel.parts[0] in NAMESPACES or rel == Path("index.html"):
            continue
        dst = stage / rel
        if dst.exists():
            if dst.is_dir():
                raise ValueError(f"archived file collides with current directory: {rel}")
            continue
        if (copy_prefixes is not None and src.suffix.lower() not in (".html", ".htm")
                and rel.parts[0] not in copy_prefixes):
            continue
        dst.parent.mkdir(parents=True, exist_ok=True)
        if src.suffix.lower() in (".html", ".htm"):
            dst.write_text(redirect_html(_archive_url(rel, archive), label), encoding="utf-8")
            redirects += 1
        else:
            shutil.copyfile(src, dst)
            files += 1
    return files, redirects


def add_current_nav(path: Path, current: str) -> None:
    """The landing of the current (2.x) site: an explicit way to the 1.x archive and the recovery installer."""
    content = path.read_text(encoding="utf-8")
    nav = ('<nav aria-label="Caravel generations" style="margin:2rem auto;padding:1rem;'
           'border:1px solid #aa852f;border-radius:8px">'
           f'<strong>Caravel {current}</strong> · '
           '<a href="/caravel/versions/">All versions</a> · '
           '<a href="/caravel/v1/">Caravel 1.x archive (1.2.2, with the Academy lessons)</a> · '
           '<a href="/caravel/v1/webapp/installer/">Recovery installer (UBOOT mode for M-Flasher)</a>'
           '</nav>')
    if 'href="/caravel/versions/"' in content:
        return
    if "</main>" in content:
        content = content.replace("</main>", nav + "\n</main>", 1)
    elif "</body>" in content:
        content = content.replace("</body>", nav + "\n</body>", 1)
    else:
        raise ValueError("current landing has no </main> or </body> for version navigation")
    path.write_text(content, encoding="utf-8")


def add_archive_note(path: Path, archived: str, current: str) -> None:
    """The landing of the archived 1.x site: say that it is an archive and point to the current release."""
    content = path.read_text(encoding="utf-8")
    note = ('<aside id="archive-note" style="margin:1rem auto;padding:.8rem 1rem;border:1px solid #aa852f;'
            'border-radius:8px;max-width:960px">'
            f'<strong>Archive: Caravel {archived}.</strong> Caravel {current} is the current release: '
            '<a href="/caravel/">current site</a> · <a href="/caravel/versions/">All versions</a>.</aside>')
    if 'id="archive-note"' in content:
        return
    if "<main>" in content:
        content = content.replace("<main>", "<main>\n" + note, 1)
    elif "</body>" in content:
        content = content.replace("</body>", note + "\n</body>", 1)
    else:
        raise ValueError("archived landing has no <main> or </body> for the archive note")
    path.write_text(content, encoding="utf-8")


def redirect_retired(stage: Path) -> int:
    """Lead the known URLs of the retired 0.x site to the page that replaced them. A path of the site is never replaced."""
    for old, target in RETIRED.items():
        page = stage / old / "index.html"
        if page.exists():
            raise ValueError(f"retired URL collides with a page of the site: {old}")
        page.parent.mkdir(parents=True, exist_ok=True)
        page.write_text(redirect_html(BASE + target, "the current Caravel site"), encoding="utf-8")
    return len(RETIRED)


def activate_current(v1: Path, current: Path, stage: Path) -> dict:
    """Make the verified current (2.x) site the default; keep 1.x under /v1/.

    /v1/ is already staged by dual_site.build_current. Old root URLs of 1.x stay reachable: version-unique downloads
    byte-identical, old-only HTML pages as redirects into the archive.
    """
    for src in (v1, current):
        for reserved in NAMESPACES:
            if (src / reserved).exists():
                raise ValueError(f"site collides with generation namespace: {src / reserved}")
    if not (stage / "v1").is_dir():
        raise ValueError("missing complete version namespaces")
    for entry in current.iterdir():
        dest = stage / entry.name
        if dest.exists():
            raise ValueError(f"default route collides with reserved path: {entry.name}")
        if entry.is_dir():
            shutil.copytree(entry, dest)
        elif entry.is_file():
            shutil.copyfile(entry, dest)
        else:
            raise ValueError(f"unsupported site entry: {entry}")
    add_current_nav(stage / "index.html", _version_of(current))
    files, redirects = preserve_old_root_urls(v1, stage, "v1", "Caravel 1.x archive",
                                              copy_prefixes=("firmware", "performance"))
    return {"v1_files": files, "v1_redirects": redirects, "retired_redirects": redirect_retired(stage)}


def _version_of(site: Path) -> str:
    match = re.search(r'<span class="pill">v([0-9][^<]*)</span>', (site / "index.html").read_text(encoding="utf-8"))
    if not match:
        raise ValueError("current landing has no version pill")
    return match[1]


def version_chooser(html_page: str) -> str:
    """The existing chooser uses root-relative links; host it at /versions/."""
    if "<head>" not in html_page:
        raise ValueError("version chooser lacks <head>")
    return html_page.replace("<head>", f'<head><base href="{BASE}">', 1)
