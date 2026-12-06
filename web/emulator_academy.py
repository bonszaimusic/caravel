#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""Prepare a built emulator (build/emu) for the 2.x site: Academy off, FX integration panel hidden.

web/emu/index.html imports ./tutorial_data.mjs statically, so deleting that file (the closed file list of the verified site
has no room for it) would stop the whole emulator module. The Academy lessons were written for the 1.x screens and are not
verified against the 2.x UI, so the 2.x emulator carries an EMPTY lesson set and hides the launcher; the page already knows
how to run with zero released stages. The lessons stay in the /v1/ archive. The 2.x profile of the emulator also shows the
panel "SHIMMER · AUDIO PROBE" (an integration aid of the build, "not the final native UI"); the public page hides it.
Both changes live here, in the site composition: the tag's sources stay untouched. Fail-closed: the markers must be found
exactly once.

  python3 web/emulator_academy.py build/emu
"""
import re
import sys
from pathlib import Path

IMPORT = re.compile(r'^import \{ TOUR_AMBIENT_STAGES, TOUR_LESSONS, TOUR_PRESETS \} from "\./tutorial_data\.mjs";\n', re.M)
STUB = ("// Caravel 2.x: the Academy lessons were written for the 1.x screens and live in the /v1/ archive.\n"
        "const TOUR_AMBIENT_STAGES = [], TOUR_LESSONS = [], TOUR_PRESETS = [];\n")
HIDE = "\n.tour-launch { display:none !important; }\n#shimmer-probe { display:none !important; }\n"


def apply(emu):
    emu = Path(emu)
    page = emu / "index.html"
    text = page.read_text(encoding="utf-8")
    text, count = IMPORT.subn(lambda match: STUB, text)
    if count != 1:
        raise ValueError("emulator page has no tutorial_data import to replace")
    if text.count("</style>") < 1 or text.count('class="tour-launch"') != 1 or text.count('id="shimmer-probe"') != 1:
        raise ValueError("emulator page lost the Academy launcher or FX probe panel markers")
    text = text.replace("</style>", HIDE + "</style>", 1)
    page.write_text(text, encoding="utf-8")
    (emu / "tutorial_data.mjs").unlink(missing_ok=True)
    return text


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    try:
        apply(sys.argv[1])
    except (ValueError, OSError) as error:
        raise SystemExit("academy switch-off refused: " + str(error))
    print("Emulator " + sys.argv[1] + ": Academy off (empty lesson set, launcher hidden, tutorial_data.mjs removed), FX probe panel hidden")


if __name__ == "__main__":
    main()
