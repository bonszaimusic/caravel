#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""web/v1_academy_banner.py: the /v1/ Academy says it shows Caravel 1.x; once, fail-closed, on the real emulator page."""
import pathlib
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "web"))
import v1_academy_banner as vb


class V1AcademyBannerTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.site = pathlib.Path(self.temp.name)
        (self.site / "v1/emulator").mkdir(parents=True)

    def page(self, text):
        (self.site / vb.PAGE).write_text(text, encoding="utf-8")

    def test_the_real_emulator_page_gets_the_banner_once(self):
        real = (ROOT / "web/emu/index.html").read_text(encoding="utf-8").replace("@VERSION@", "v1.2.2").replace("@PREVIEW@", "")
        self.page(real)
        first = vb.apply(self.site)
        self.assertEqual(first.count(vb.MARK), 1)
        self.assertIn("These lessons show Caravel 1.x; the controls of 2.x are different.", first)
        self.assertLess(first.index(vb.MARK), first.index('id="tour-toggle"'))
        self.assertEqual(vb.apply(self.site), first)                         # a second run changes nothing

    def test_refuses_a_page_that_is_not_the_1x_emulator(self):
        for text in ('<small class="version">v1.2.2</small>',                    # no body
                     '<body><small class="version">v2.1.1</small>',              # not the 1.x archive
                     '<body><body><small class="version">v1.2.2</small>'):       # two bodies
            self.page(text)
            with self.assertRaises(ValueError):
                vb.apply(self.site)


if __name__ == "__main__":
    unittest.main()
