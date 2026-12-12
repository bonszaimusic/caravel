#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""The old 2.x guides under /tutorials/ point to the user manual (/manual/): the one table, the pages, the check.

  python3 web/guide_redirects.py SITE      check a composed site (web/pages_site.sh, after web/manual_site.py)

The manual replaced the single-topic guides (owner decision 2026-12-10). web/v2_docs.py still publishes the guide sources,
but renders each page listed here with a target as a static redirect (meta refresh, canonical link and a visible link, so old
links from videos, the README and forums keep working) and each page without a target as the old guide under an
"Outdated, see the manual" banner, except the pages in CURRENT (the release notes), which stay without it. The check fails when a page of the table is missing, a redirect points elsewhere, or a
target page, anchor or section number does not exist in the built manual.
"""
import html
from pathlib import Path
import posixpath
import re
import sys

# Published guide page -> (manual target relative to manual/, the section number its heading carries) or None (no chapter
# fits: the page stays, with the banner). "" is the manual's start page. A new guide page needs an entry here.
REDIRECTS = {
    "tutorials/index.html": ("", ""),
    "tutorials/start-here/index.html": ("first-steps/", "3"),
    "tutorials/basics/index.html": ("workflow/", "2"),
    "tutorials/engine-analog/index.html": ("analog/", "13"),
    "tutorials/engine-phys/index.html": ("phys/", "14"),
    "tutorials/engine-sem/index.html": ("sem/", "15"),
    "tutorials/engine-hades/index.html": ("hades/", "16"),
    "tutorials/engine-drone/index.html": ("drone/", "17"),
    "tutorials/engine-ensemble/index.html": ("ensemble/", "18"),
    "tutorials/seq-arp/index.html": ("seq/", "11"),
    "tutorials/capture/index.html": ("seq/#112-loop-capture-what-you-play", "11.2"),
    "tutorials/home-performance/index.html": ("workflow/#22-play", "2.2"),
    "tutorials/harmony-live/index.html": ("sel/", "5"),
    "tutorials/elastic-first-steps/index.html": ("lfo/#74-elastic-and-springs-knobs-that-spring-back", "7.4"),
    "tutorials/elastic-linked-springs/index.html": ("lfo/#74-elastic-and-springs-knobs-that-spring-back", "7.4"),
    "tutorials/elastic-ambient-recipes/index.html": None,
    "tutorials/filter-fx/index.html": ("fx/", "4"),
    "tutorials/midi-sync/index.html": ("connectivity/", "20"),
    "tutorials/help/index.html": None,
    "tutorials/home-and-stasis/index.html": ("fx/#43-stasis-region-texture-and-setup", "4.3"),
    "tutorials/random-morph-journey/index.html": ("lfo/#72-random-a-random-change-and-back", "7.2"),
    "tutorials/release-notes/index.html": None,
    "tutorials/screens-and-sets/index.html": ("workflow/#26-page-sets-what-play-shows", "2.6"),
    "tutorials/engines/index.html": ("edit/#85-edit-set-engine-and-sound", "8.5"),
    "tutorials/engine-tips/index.html": None,
}
# Pages that stay and are current, so they carry no "Outdated" banner: the release notes are rewritten for every release.
CURRENT = frozenset({"tutorials/release-notes/index.html"})
MARK = 'name="caravel-guide-redirect"'
BANNER_ID = "outdated-guide"


def target(page, from_page=None):
    """the href of PAGE's manual target, relative to FROM_PAGE (default: PAGE itself); None for a page that stays"""
    entry = REDIRECTS[page]
    if entry is None:
        return None
    up = posixpath.relpath("manual", posixpath.dirname(from_page or page))
    return up + "/" + entry[0]


def redirect_page(page, old_title, style):
    """a static redirect to the manual: works without JavaScript, keeps the old URL alive, is not indexed"""
    href, number = html.escape(target(page)), REDIRECTS[page][1]
    where = f"section {number}" if "." in number else f"chapter {number}" if number else "the start page"
    return ('<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">'
            f'<meta {MARK} content="{href}"><meta http-equiv="refresh" content="0; url={href}"><link rel="canonical" href="{href}">'
            f'<meta name="robots" content="noindex"><title>Moved to the Caravel manual</title><style>{style}</style></head><body>'
            f'<main><h1>{html.escape(old_title)}</h1><p>This guide moved to the <strong>Caravel manual</strong>, {where}:</p>'
            f'<p><a href="{href}">Open the Caravel manual</a></p></main></body></html>\n')


def banner(page):
    """the notice on top of a guide that stays (no chapter fits)"""
    href = html.escape(target("tutorials/index.html", page))
    return (f'<aside id="{BANNER_ID}" style="border:2px solid #ffbd58;border-radius:10px;padding:12px 16px;margin:16px 0">'
            f'<strong>Outdated, see the manual.</strong> This guide is archived and no longer updated. The '
            f'<a href="{href}">Caravel manual</a> describes every page and every knob of the current firmware.</aside>')


def check(site):
    """every page of the table exists in SITE and does what the table says; every target resolves in SITE/manual/"""
    site, bad = Path(site), []
    for page, entry in REDIRECTS.items():
        path = site / page
        if not path.is_file():
            bad.append(f"{page}: missing")
            continue
        text = path.read_text(encoding="utf-8")
        if entry is None:
            if page in CURRENT:
                if f'id="{BANNER_ID}"' in text or MARK in text:
                    bad.append(f"{page}: is current, but carries the outdated banner or a redirect")
            elif f'id="{BANNER_ID}"' not in text or MARK in text:
                bad.append(f"{page}: stays, but has no outdated banner")
            continue
        href = target(page)
        if f'<meta {MARK} content="{html.escape(href)}">' not in text or f'url={html.escape(href)}"' not in text:
            bad.append(f"{page}: does not redirect to {href}")
        file, _, anchor = entry[0].partition("#")
        manual = site / "manual" / file / "index.html"
        if not manual.is_file():
            bad.append(f"{page}: manual/{file} does not exist")
            continue
        number = re.escape(entry[1])
        heading = (rf'<h[23] id="{re.escape(anchor)}"><span class="sn">{number}</span>' if anchor
                   else rf'<h1 id="top"><span class="cn">{number}</span>' if entry[1] else r"<h1>Caravel manual</h1>")
        if not re.search(heading, manual.read_text(encoding="utf-8")):
            bad.append(f"{page}: manual/{entry[0]} has no heading {entry[1] or 'Caravel manual'}"
                       + (f" with id {anchor}" if anchor else ""))
    return bad


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    bad = check(sys.argv[1])
    for line in bad:
        print("  - " + line)
    moved = sum(entry is not None for entry in REDIRECTS.values())
    print(f"guide redirects: {moved} pages to the manual, {len(REDIRECTS) - moved} with the outdated banner "
          f"{'FAILED' if bad else 'OK'}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
