#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""web/v2_docs.py: 2.x guides from a pinned documentation commit, added to a verified site, nothing else changed."""
import json
import pathlib
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "web"))
import v2_docs


class DocsTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = pathlib.Path(self.temp.name)
        self.repo = self.root / "repo"
        self.repo.mkdir()
        self.git("init", "-q")
        self.git("config", "user.email", "t@example.invalid")
        self.git("config", "user.name", "t")
        for name in v2_docs.PAGES:
            self.write(name, f"# Title of {name}\n\nBody ![shot](img/one-sound.png) of {name}.\n" if name.startswith("docs/tutorials/") and "/img/" not in name
                       else f"# Title of {name}\n\nBody of {name}. Status: prepared, not published.\n")
        self.write("docs/tutorials/img/one-sound.png", b"\x89PNG fixture")
        self.write("web/other.py", "print('code')\n")
        self.release = self.commit("release")
        self.write("docs/release-2.2.0.md", "# Caravel 2.2.0\n\nStatus: published.\n")
        self.write("CHANGELOG.md", "changelog\n")
        self.docs = self.commit("docs")
        self.site = self.root / "site"
        (self.site / "firmware").mkdir(parents=True)
        (self.site / "firmware/release-build.json").write_text(json.dumps(
            {"version": "2.0.0", "source": {"commits": {".": self.release}}}))
        (self.site / "firmware/caravel-2.0.0.fwsc").write_bytes(b"package")
        (self.site / "emulator").mkdir()
        (self.site / "emulator/index.html").write_bytes(b"emulator")
        (self.site / "index.html").write_text(
            "<main><p>Edit sounds, sequences, banks and samples from the computer.</p></main>")

    def git(self, *args):
        return subprocess.check_output(["git", "-C", str(self.repo), *args], text=True).strip()

    def write(self, name, content):
        path = self.repo / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(content if isinstance(content, bytes) else content.encode())

    def commit(self, message):
        self.git("add", "-A")
        self.git("commit", "-q", "-m", message)
        return self.git("rev-parse", "HEAD")

    def build(self, docs=None, release=None, site=None):
        return v2_docs.build(site or self.site, self.repo, release or self.release, docs or self.docs, self.root / "out")

    def test_guides_come_from_the_pinned_commit(self):
        receipt = self.build()
        out = self.root / "out"
        notes = (out / "tutorials/release-notes/index.html").read_text()
        self.assertIn("Status: published.", notes)
        self.assertNotIn("not published", notes)
        self.assertEqual(receipt["docs_commit"], self.docs)
        self.assertEqual(receipt["release_commit"], self.release)
        self.assertTrue((out / "tutorials/assets/img/one-sound.png").is_file())
        self.assertFalse((out / "tutorials/audio-engine-diagrams").exists())   # the 1.0 diagrams show AFTERBURNER, not for 2.x
        self.assertIn("1.x archive", notes)
        self.assertTrue((out / "tutorials/source/docs/tutorials/basics.md").is_file())   # every source stays published

    def test_the_manual_replaces_the_guides(self):
        self.build()
        out = self.root / "out"
        index = (out / "tutorials/index.html").read_text()
        self.assertIn('http-equiv="refresh" content="0; url=../manual/"', index)
        self.assertIn('<link rel="canonical" href="../manual/">', index)
        self.assertIn('<a href="../manual/">Open the Caravel manual</a>', index)
        elastic = (out / "tutorials/elastic-first-steps/index.html").read_text()
        self.assertIn("url=../../manual/lfo/#74-elastic-and-springs-knobs-that-spring-back", elastic)
        self.assertIn("section 7.4", elastic)
        self.assertNotIn("Body", elastic)
        for page, entry in v2_docs.guide_redirects.REDIRECTS.items():
            text = (out / page).read_text()
            self.assertEqual(entry is None and page not in v2_docs.guide_redirects.CURRENT, 'id="outdated-guide"' in text, page)
            self.assertNotIn(">Guides<", text, page)
        notes = (out / "tutorials/release-notes/index.html").read_text()
        self.assertNotIn("Outdated, see the manual.", notes)                   # the release notes are current
        self.assertIn('href="../../manual/index.html"', notes)
        tips = (out / "tutorials/engine-tips/index.html").read_text()
        self.assertIn("Outdated, see the manual.", tips)
        self.assertIn('<a href="../../manual/">Caravel manual</a>', tips)
        self.assertLess(tips.index('id="outdated-guide"'), tips.index("<main>"))
        landing = (out / "index.html").read_text()
        self.assertIn('<a href="manual/">MANUAL', landing)
        self.assertIn('href="manual/workflow/#26-page-sets-what-play-shows"', landing)
        self.assertNotIn('href="tutorials/"', landing)

    def test_every_guide_page_needs_a_decision(self):
        table = dict(v2_docs.guide_redirects.REDIRECTS)
        del v2_docs.guide_redirects.REDIRECTS["tutorials/help/index.html"]
        self.addCleanup(v2_docs.guide_redirects.REDIRECTS.update, table)
        with self.assertRaisesRegex(ValueError, "redirect table differ: tutorials/help/index.html"):
            self.build()

    def test_only_the_landing_changes_and_it_points_to_the_archive_academy(self):
        self.build()
        out = self.root / "out"
        for name in ("firmware/release-build.json", "firmware/caravel-2.0.0.fwsc", "emulator/index.html"):
            self.assertEqual((out / name).read_bytes(), (self.site / name).read_bytes())
        landing = (out / "index.html").read_text()
        self.assertIn('id="v2-release-status"', landing)
        self.assertIn("v1/emulator/#stage-1", landing)
        self.assertIn("Edit sounds, sequences and user presets", landing)
        self.assertFalse((self.site / "tutorials").exists())

    def test_pin_must_descend_from_the_release_and_change_only_documentation(self):
        self.write("web/other.py", "print('changed code')\n")
        code = self.commit("code")
        with self.assertRaisesRegex(ValueError, "non-documentation"):
            self.build(docs=code)
        with self.assertRaisesRegex(ValueError, "descend"):
            self.build(docs=self.release, release=self.docs)
        with self.assertRaisesRegex(ValueError, "full release"):
            self.build(docs="abc")

    def test_release_record_must_match(self):
        record = self.site / "firmware/release-build.json"
        for broken in ({"version": "1.2.2", "source": {"commits": {".": self.release}}},
                       {"version": "2.0.0", "source": {"commits": {".": "0" * 40}}}):
            record.write_text(json.dumps(broken))
            with self.assertRaisesRegex(ValueError, "mismatch"):
                self.build()

    def test_refuse_existing_tutorials_output_and_unlisted_images(self):
        (self.site / "tutorials").mkdir()
        with self.assertRaisesRegex(ValueError, "existing tutorials"):
            self.build()
        (self.site / "tutorials").rmdir()
        (self.root / "out").mkdir()
        with self.assertRaisesRegex(ValueError, "output exists"):
            self.build()
        (self.root / "out").rmdir()
        self.write("docs/tutorials/basics.md", "# Basics\n\n![x](img/other.png)\n")
        self.write("docs/tutorials/img/other.png", b"x")
        docs = self.commit("bad image")
        with self.assertRaisesRegex(ValueError, "unselected image"):
            self.build(docs=docs)


if __name__ == "__main__":
    unittest.main()
