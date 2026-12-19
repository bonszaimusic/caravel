#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""Link the user manual (/manual/) prominently from the current site.

  python3 web/manual_links.py SITE

Runs in web/pages_site.sh on the composed site, after web/manual_site.py has written SITE/manual/. It adds a highlighted
MANUAL entry to the header of the landing page, the emulator, the installer and the editor (before DOCS) and a manual banner
at the top of the landing page. The headers come from the release tag's own tooling, so the links are added here, from main,
like the installer text correction. The /v1/ archive and the redirects of the retired 0.x URLs stay untouched. A page whose header already links
the manual is left as it is. Fails closed: a missing or doubled marker, or any link into /manual/ anywhere in the current site
(guides included) whose target does not exist, stops the build.
"""
from pathlib import Path
import re
import sys

DOCS = '<a href="https://github.com/bonszaimusic/caravel" target="_blank" rel="noopener">DOCS</a>'
PAGES = {"index.html": "", "emulator/index.html": "../", "webapp/installer/index.html": "../../",
         "webapp/editor/index.html": "../../"}
BASE = "/caravel/"
ARCHIVES = ("v1/", "classic/", "0.13/", "manual/")
PILL = ("background:var(--amb);color:var(--onamb);border-radius:99px;padding:3px 10px;font-weight:700;"
        "text-decoration:none")
BANNER = ('<section class="box" id="manual-banner" style="border:2px solid var(--amb)"><span class="tag">MANUAL</span>'
          '<h2 style="margin-top:6px"><a href="manual/">Caravel manual: every page, every knob</a></h2>'
          '<p>23 chapters from switching on to saving projects, one per button, with search, an A to Z index and a '
          'PLAY ALL / PLAY LEAN / BUILD filter. Checked against the firmware it describes.</p>'
          f'<p><a href="manual/" style="{PILL};display:inline-block;padding:7px 16px">Open the manual</a> &nbsp; '
          '<a href="manual/print.html">Whole manual on one page (print or PDF)</a></p></section>')


def nav_link(up):
    return f'<a href="{up}manual/" style="{PILL}">MANUAL</a>'


def header(text):
    """the header nav up to its DOCS link (a link to the manual elsewhere on the page, e.g. in the landing box, does not count)"""
    end = text.find(DOCS)
    start = text.rfind("<nav", 0, end)
    return text[start:end] if end >= 0 and start >= 0 else ""


def add(site):
    site = Path(site)
    if not (site / "manual/index.html").is_file():
        raise ValueError("the site has no manual/index.html")
    for rel, up in PAGES.items():
        page = site / rel
        text = page.read_text(encoding="utf-8")
        if f'href="{up}manual/"' not in header(text):
            if text.count(DOCS) != 1:
                raise ValueError(f"{rel}: DOCS header link missing or doubled")
            text = text.replace(DOCS, nav_link(up) + DOCS, 1)
        if rel == "index.html" and 'id="manual-banner"' not in text:
            if text.count("<main>") != 1:
                raise ValueError("index.html: <main> missing or doubled")
            text = text.replace("<main>", "<main>\n" + BANNER, 1)
        page.write_text(text, encoding="utf-8")


def check(site):
    """every link into manual/ from the current site (not the archives) resolves; every page above has its header link"""
    site = Path(site).resolve()
    bad, seen = [], 0
    for rel, up in PAGES.items():
        if f'href="{up}manual/"' not in header((site / rel).read_text(encoding="utf-8")):
            bad.append(f"{rel}: no MANUAL link in the header")
    for page in sorted(site.rglob("*.html")):
        rel = page.relative_to(site).as_posix()
        if rel.startswith(ARCHIVES):
            continue
        for ref in re.findall(r'href="([^"#?]*manual/[^"#?]*)', page.read_text(encoding="utf-8")):
            if re.match(r"[a-z]+:", ref):
                continue
            # a redirect page names its target from the site root: /caravel/manual/...
            target = (site / ref[len(BASE):] if ref.startswith(BASE) else page.parent / ref).resolve()
            if target.is_dir():
                target = target / "index.html"
            seen += 1
            if site / "manual" not in target.parents or not target.is_file():
                bad.append(f"{rel}: {ref} does not resolve inside manual/")
    return bad, seen


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    try:
        add(sys.argv[1])
    except (ValueError, OSError) as error:
        raise SystemExit("manual links refused: " + str(error))
    bad, seen = check(sys.argv[1])
    for b in bad:
        print("  - " + b)
    print(f"manual links: {len(PAGES)} headers, landing banner, {seen} links into manual/ {'FAILED' if bad else 'OK'}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
