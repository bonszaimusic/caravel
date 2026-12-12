#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""web/emulator_academy.py: the 2.x emulator carries an empty Academy, hides the launcher and the FX probe panel (no data import left)."""
import pathlib
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "web"))
import emulator_academy

IMPORT = 'import { TOUR_AMBIENT_STAGES, TOUR_LESSONS, TOUR_PRESETS } from "./tutorial_data.mjs";\n'


class AcademySwitchOffTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.emu = pathlib.Path(self.temp.name)

    def page(self, text):
        (self.emu / "index.html").write_text(text, encoding="utf-8")
        (self.emu / "tutorial_data.mjs").write_text("export const TOUR_AMBIENT_STAGES = [{}];\n")

    def test_stub_replaces_import_and_launcher_is_hidden(self):
        self.page('<style>a{}</style><section id="shimmer-probe" hidden></section><div class="tour-launch"></div><script type="module">\n' + IMPORT + 'run();</script>')
        text = emulator_academy.apply(self.emu)
        self.assertNotIn("tutorial_data.mjs", text)
        self.assertIn("const TOUR_AMBIENT_STAGES = [], TOUR_LESSONS = [], TOUR_PRESETS = [];", text)
        self.assertIn(".tour-launch { display:none !important; }", text)
        self.assertIn("#shimmer-probe { display:none !important; }", text)
        self.assertFalse((self.emu / "tutorial_data.mjs").exists())

    def test_a_switched_off_page_is_accepted_once_more(self):
        """web/emu/build.sh (2.x profile) switches the page off; the Pages job then runs apply() again"""
        self.page('<style>a{}</style><section id="shimmer-probe" hidden></section><div class="tour-launch"></div><script type="module">\n' + IMPORT + 'run();</script>')
        first = emulator_academy.apply(self.emu)
        (self.emu / "tutorial_data.mjs").write_text("export const TOUR_AMBIENT_STAGES = [{}];\n")
        self.assertEqual(emulator_academy.apply(self.emu), first)
        self.assertFalse((self.emu / "tutorial_data.mjs").exists())

    def test_refuses_a_page_without_the_markers(self):
        probe = '<section id="shimmer-probe"></section>'
        for text in ('<style></style>' + probe + '<div class="tour-launch"></div>',                    # no import
                     "<style></style>" + probe + IMPORT,                                               # no launcher
                     '<style></style><div class="tour-launch"></div><div class="tour-launch"></div>' + probe + IMPORT,
                     '<style></style><div class="tour-launch"></div>' + IMPORT):                       # no probe panel
            self.page(text)
            with self.assertRaises(ValueError):
                emulator_academy.apply(self.emu)

    def test_the_real_emulator_page_carries_the_markers(self):
        real = (ROOT / "web/emu/index.html").read_text(encoding="utf-8").replace("@VERSION@", "2.0.0").replace("@PREVIEW@", "")
        self.page(real)
        text = emulator_academy.apply(self.emu)
        self.assertNotIn('"./tutorial_data.mjs"', text)
        # everything the page does with the lesson data still has its constants
        self.assertIn("TOUR_AMBIENT_STAGES.flatMap", text)
        self.assertIn("const TOUR_RELEASED_STAGES = TOUR_AMBIENT_STAGES.length;", text)
        # the page's own script still finds its panel (it sets .hidden on it); only CSS hides it
        self.assertIn("document.getElementById(\"shimmer-probe\")", text)
        self.assertEqual(text.count('id="shimmer-probe"'), 1)


if __name__ == "__main__":
    unittest.main()
