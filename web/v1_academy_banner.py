#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""The 1.x Academy in the /v1/ archive says that it shows Caravel 1.x (owner decision 2026-12-12: freeze and label it).

  python3 web/v1_academy_banner.py SITE     add the banner to SITE/v1/emulator/index.html (a composed site)

The /v1/ archive is rebuilt byte for byte from the 1.x tag with that tag's own tooling (web/legacy_v1_site.sh), so the
banner cannot live in the tag: it is added afterwards, in the composition of the current site, like the manual links.
web/pages_site.sh calls it (since 2.2.0) after web/guide_redirects.py and before the final check_generation_site runs.

Fail-closed: the page must have exactly one <body> and the version label of the archive; a page that already carries the
banner is left as it is (the step may run twice).
"""
import sys
from pathlib import Path

PAGE = "v1/emulator/index.html"
MARK = 'id="v1-academy-banner"'
BANNER = ('<div ' + MARK + ' role="note" style="margin:0;padding:10px 16px;background:#2a2410;color:#f3e6b8;'
          'border-bottom:2px solid #dcff31;font:14px/1.5 -apple-system,BlinkMacSystemFont,\'Helvetica Neue\',Arial,sans-serif">'
          '<strong>Caravel 1.x.</strong> These lessons show Caravel 1.x; the controls of 2.x are different. '
          '<a href="../../manual/" style="color:#dcff31">Manual for the current version</a> · '
          '<a href="../../emulator/" style="color:#dcff31">Current emulator</a> · A 2.x Academy follows.</div>\n')


def apply(site):
    page = Path(site) / PAGE
    text = page.read_text(encoding="utf-8")
    if text.count(MARK) == 1:
        return text
    if MARK in text or text.count("<body>") != 1 or '<small class="version">v1.' not in text:
        raise ValueError("the /v1/ emulator page lost its <body> or its 1.x version label")
    text = text.replace("<body>", "<body>\n" + BANNER, 1)
    page.write_text(text, encoding="utf-8")
    return text


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    try:
        apply(sys.argv[1])
    except (ValueError, OSError) as error:
        raise SystemExit("v1 academy banner refused: " + str(error))
    print("/v1/ emulator: banner 'These lessons show Caravel 1.x' in place")


if __name__ == "__main__":
    main()
