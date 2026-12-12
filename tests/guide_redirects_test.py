#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""web/guide_redirects.py: every old guide page redirects to a manual section that exists, or stays under the banner."""
import pathlib
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "web"))
import guide_redirects as G  # noqa: E402


class RedirectTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp = tempfile.TemporaryDirectory()
        cls.site = pathlib.Path(cls.temp.name) / "site"
        # the real manual, built from docs/manual like web/pages_site.sh does
        subprocess.run([sys.executable, str(ROOT / "web/manual_site.py"), "--out", str(cls.site / "manual"), "--release"],
                       check=True, capture_output=True)

    @classmethod
    def tearDownClass(cls):
        cls.temp.cleanup()

    def write_guides(self, table=None):
        for page, entry in (table or G.REDIRECTS).items():
            path = self.site / page
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(G.redirect_page(page, "Old guide", "") if entry else
                            f"<body><nav>x</nav>{'' if page in G.CURRENT else G.banner(page)}<main>old text</main></body>",
                            encoding="utf-8")

    def test_the_table_matches_the_built_manual(self):
        self.write_guides()
        self.assertEqual(G.check(self.site), [])

    def test_redirect_page_works_without_javascript(self):
        text = G.redirect_page("tutorials/capture/index.html", "CAPTURE", "")
        href = "../../manual/seq/#112-loop-capture-what-you-play"
        self.assertIn(f'<meta http-equiv="refresh" content="0; url={href}">', text)
        self.assertIn(f'<link rel="canonical" href="{href}">', text)
        self.assertIn(f'<a href="{href}">Open the Caravel manual</a>', text)
        self.assertIn("section 11.2", text)
        self.assertNotIn("<script", text)
        self.assertIn("chapter 2:", G.redirect_page("tutorials/basics/index.html", "x", ""))
        self.assertIn("the start page:", G.redirect_page("tutorials/index.html", "x", ""))
        self.assertEqual(G.target("tutorials/index.html"), "../manual/")

    def test_a_dead_anchor_or_wrong_section_fails(self):
        self.write_guides()
        saved = dict(G.REDIRECTS)
        self.addCleanup(G.REDIRECTS.update, saved)
        G.REDIRECTS["tutorials/capture/index.html"] = ("seq/#no-such-anchor", "11.2")
        G.REDIRECTS["tutorials/midi-sync/index.html"] = ("connectivity/", "18")
        G.REDIRECTS["tutorials/basics/index.html"] = ("nowhere/", "2")
        self.write_guides()
        bad = "\n".join(G.check(self.site))
        self.assertIn("capture/index.html: manual/seq/#no-such-anchor has no heading 11.2 with id no-such-anchor", bad)
        self.assertIn("midi-sync/index.html: manual/connectivity/ has no heading 18", bad)
        self.assertIn("basics/index.html: manual/nowhere/ does not exist", bad)

    def test_a_page_that_stays_needs_the_banner_and_a_redirect_its_target(self):
        self.write_guides()
        (self.site / "tutorials/help/index.html").write_text("<main>old text</main>", encoding="utf-8")
        (self.site / "tutorials/sel-old.html").write_text("x", encoding="utf-8")
        (self.site / "tutorials/harmony-live/index.html").write_text(
            G.redirect_page("tutorials/midi-sync/index.html", "x", ""), encoding="utf-8")
        (self.site / "tutorials/engines/index.html").unlink()
        bad = "\n".join(G.check(self.site))
        self.assertIn("help/index.html: stays, but has no outdated banner", bad)
        self.assertIn("harmony-live/index.html: does not redirect to ../../manual/sel/", bad)
        self.assertIn("engines/index.html: missing", bad)

    def test_the_release_notes_stay_current_without_the_banner(self):
        self.assertIn("tutorials/release-notes/index.html", G.CURRENT)
        self.write_guides()
        page = self.site / "tutorials/release-notes/index.html"
        page.write_text(f"<body>{G.banner(str(page.relative_to(self.site)))}<main>notes</main></body>", encoding="utf-8")
        self.assertIn("release-notes/index.html: is current, but carries the outdated banner or a redirect",
                      "\n".join(G.check(self.site)))


if __name__ == "__main__":
    unittest.main()
