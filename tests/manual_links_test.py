#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""web/manual_links.py: the MANUAL header links and the landing banner, idempotent, archives untouched, dead links fail."""
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "web"))
import manual_links as L  # noqa: E402


def page(nav_extra=""):
    return ('<html><head><style>:root{--amb:#ffaa29;--onamb:#1a1205}</style></head><body><header class="site"><nav aria-label="Caravel">'
            f'<a href="webapp/installer/">INSTALL</a>{nav_extra}{L.DOCS}</nav></header><main>\n<p>x</p></main></body></html>')


class ManualLinksTest(unittest.TestCase):
    def site(self, root, manual=True):
        for rel in list(L.PAGES) + ["v1/index.html", "tutorials/index.html"]:
            f = root / rel
            f.parent.mkdir(parents=True, exist_ok=True)
            f.write_text(page())
        if manual:
            (root / "manual").mkdir()
            (root / "manual/index.html").write_text("<html></html>")
            (root / "manual/print.html").write_text("<html></html>")
        return root

    def test_the_landing_counts_the_manual_chapters(self):
        chapters = len(list((ROOT / "docs/manual").glob("[0-9][0-9]-*.md")))
        self.assertIn(f"<p>{chapters} chapters from", Path(L.__file__).read_text(encoding="utf-8"))

    def test_adds_links_once_and_leaves_archives(self):
        with tempfile.TemporaryDirectory() as d:
            root = self.site(Path(d))
            archive = (root / "v1/index.html").read_text()
            L.add(root)
            first = {rel: (root / rel).read_text() for rel in L.PAGES}
            L.add(root)
            for rel, up in L.PAGES.items():
                text = (root / rel).read_text()
                self.assertEqual(text, first[rel], rel)
                self.assertEqual(text.count(f'href="{up}manual/"'), 3 if rel == "index.html" else 1, rel)
                self.assertLess(text.index(">MANUAL</a>"), text.index(">DOCS</a>"), rel)
            self.assertEqual((root / "index.html").read_text().count('id="manual-banner"'), 1)
            self.assertEqual((root / "v1/index.html").read_text(), archive)
            self.assertEqual(L.check(root)[0], [])

    def test_existing_header_link_is_kept(self):
        with tempfile.TemporaryDirectory() as d:
            root = self.site(Path(d))
            (root / "emulator/index.html").write_text(page('<a href="../manual/">MANUAL</a>'))
            L.add(root)
            self.assertEqual((root / "emulator/index.html").read_text().count(">MANUAL</a>"), 1)

    def test_a_manual_link_outside_the_header_does_not_replace_the_header_link(self):
        # the landing box of web/v2_docs.py links manual/ in <main>: the header still needs its MANUAL entry (2026-12-10)
        with tempfile.TemporaryDirectory() as d:
            root = self.site(Path(d))
            (root / "index.html").write_text(page().replace("<p>x</p>", '<p><a href="manual/">MANUAL — every page</a></p>'))
            self.assertIn("index.html: no MANUAL link in the header", L.check(root)[0])
            L.add(root)
            text = (root / "index.html").read_text()
            self.assertIn(L.nav_link("") + L.DOCS, text)
            self.assertEqual(L.check(root)[0], [])

    def test_fails_closed(self):
        with tempfile.TemporaryDirectory() as d:
            with self.assertRaises(ValueError):
                L.add(self.site(Path(d), manual=False))
        with tempfile.TemporaryDirectory() as d:
            root = self.site(Path(d))
            (root / "webapp/editor/index.html").write_text(page().replace(L.DOCS, ""))
            with self.assertRaises(ValueError):
                L.add(root)
        with tempfile.TemporaryDirectory() as d:
            root = self.site(Path(d))
            L.add(root)
            (root / "tutorials/index.html").write_text('<a href="../manual/missing.html">x</a>')
            bad, _ = L.check(root)
            self.assertTrue(any("missing.html" in b for b in bad))
            # redirects of old URLs name the target from the site root
            (root / "tutorials/index.html").write_text('<a href="/caravel/manual/">x</a>')
            self.assertEqual(L.check(root)[0], [])
            (root / "tutorials/index.html").write_text('<a href="/caravel/manual/missing/">x</a>')
            self.assertTrue(any("missing" in b for b in L.check(root)[0]))


if __name__ == "__main__":
    unittest.main()
