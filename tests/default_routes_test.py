#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""Pure-stdlib tests for the default routes, the 1.x archive and the retired 0.x URLs."""
import pathlib
import shutil
import sys
import tempfile
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "web"))
import default_routes


class DefaultRoutesTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = pathlib.Path(self.temp.name)
        self.old = self.root / "old"
        self.new = self.root / "new"
        self.stage = self.root / "stage"
        self.old.mkdir()
        self.new.mkdir()
        self.stage.mkdir()

    def put(self, root, rel, content):
        dest = root / rel
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(content.encode() if isinstance(content, str) else content)
        return dest

    def fixture(self):
        self.put(self.old, "index.html", "<html><main>1.x</main></html>")
        self.put(self.old, "emulator/index.html", "1.x emulator")
        self.put(self.old, "firmware/caravel-1.2.2.fwsc", b"1.x package immutable")
        self.put(self.old, "firmware/SHA256SUMS", "old digest\n")
        self.put(self.old, "tutorials/a/index.html", "Old only lesson")
        self.put(self.new, "index.html", '<html><main><span class="pill">v2.0.0</span></main></html>')
        self.put(self.new, "emulator/index.html", "2.x emulator")
        self.put(self.new, "firmware/caravel-2.0.0.fwsc", b"new package immutable")
        self.put(self.new, "firmware/SHA256SUMS", "new digest\n")
        self.put(self.new, "tutorials/index.html", "New guides")
        shutil.copytree(self.old, self.stage / "v1")

    def test_default_uses_current_site_and_the_archive(self):
        self.fixture()
        result = default_routes.activate_current(self.old, self.new, self.stage)
        self.assertEqual(result, {"v1_files": 1, "v1_redirects": 1, "retired_redirects": len(default_routes.RETIRED)})
        self.assertEqual((self.stage / "emulator/index.html").read_text(), "2.x emulator")
        self.assertEqual((self.stage / "v1/emulator/index.html").read_text(), "1.x emulator")
        self.assertEqual((self.stage / "firmware/SHA256SUMS").read_text(), "new digest\n")
        self.assertEqual((self.stage / "firmware/caravel-1.2.2.fwsc").read_bytes(), b"1.x package immutable")
        deep = (self.stage / "tutorials/a/index.html").read_text()
        for needle in ("/caravel/v1/tutorials/a/", "location.search+location.hash", 'robots" content="noindex"'):
            self.assertIn(needle, deep)

    def test_retired_urls_redirect_and_never_replace_a_page(self):
        self.fixture()
        default_routes.activate_current(self.old, self.new, self.stage)
        for old, target in (("classic", ""), ("0.13/emulator", "emulator/"), ("changelog", "tutorials/release-notes/"),
                            ("tutorials/stasis", "manual/fx/")):
            self.assertIn('content="0;url=/caravel/%s"' % target, (self.stage / old / "index.html").read_text())
        for target in default_routes.RETIRED.values():
            self.assertNotRegex(target, r"^(?:classic|0\.13)")
        with self.assertRaisesRegex(ValueError, "retired URL collides"):
            default_routes.redirect_retired(self.stage)

    def test_version_chooser_anchors_to_root_not_versions(self):
        page = '<html><head><title>Versions</title></head><body><a href="v1/">1.x</a></body></html>'
        self.assertIn('<base href="/caravel/">', default_routes.version_chooser(page))
        with self.assertRaisesRegex(ValueError, 'head'):
            default_routes.version_chooser('broken')

    def test_refuse_reserved_input_paths(self):
        self.fixture()
        self.put(self.new, "0.13/index.html", "evil namespace collision")
        with self.assertRaisesRegex(ValueError, "namespace"):
            default_routes.activate_current(self.old, self.new, self.stage)
        self.assertFalse((self.stage / "0.13").exists())

    def test_refuse_missing_namespaced_copy(self):
        self.fixture()
        shutil.rmtree(self.stage / "v1")
        with self.assertRaisesRegex(ValueError, "missing complete"):
            default_routes.activate_current(self.old, self.new, self.stage)

    def test_refuse_invalid_new_landing(self):
        self.fixture()
        self.put(self.new, "index.html", '<span class="pill">v2.0.0</span> no closing tags')
        with self.assertRaisesRegex(ValueError, "no </main>"):
            default_routes.activate_current(self.old, self.new, self.stage)

    def test_inputs_are_not_modified(self):
        self.fixture()
        read = lambda root: {p.relative_to(root).as_posix(): p.read_bytes() for p in root.rglob("*") if p.is_file()}
        before = read(self.old), read(self.new)
        default_routes.activate_current(self.old, self.new, self.stage)
        self.assertEqual(before, (read(self.old), read(self.new)))

    def test_archive_redirects_name_their_archive(self):
        self.put(self.old, "tutorials/only-here/index.html", "page")
        self.put(self.old, "emulator/receipt.json", "{}")
        self.put(self.old, "firmware/caravel-1.2.2.fwsc", b"pkg")
        files, redirects = default_routes.preserve_old_root_urls(
            self.old, self.stage, "v1", "Caravel 1.x archive", copy_prefixes=("firmware",))
        self.assertEqual((files, redirects), (1, 1))
        page = (self.stage / "tutorials/only-here/index.html").read_text()
        self.assertIn("/caravel/v1/tutorials/only-here/", page)
        self.assertIn("Caravel 1.x archive", page)
        self.assertEqual((self.stage / "firmware/caravel-1.2.2.fwsc").read_bytes(), b"pkg")
        self.assertFalse((self.stage / "emulator/receipt.json").exists())   # runtime files stay in the archive
        self.assertEqual(default_routes._archive_url(pathlib.Path("a/index.html"), "v1"), "/caravel/v1/a/")

    def test_current_landing_and_archive_notes_are_added_once(self):
        landing = self.put(self.stage, "index.html", '<main><span class="pill">v2.0.0</span></main>')
        default_routes.add_current_nav(landing, "2.0.0")
        default_routes.add_current_nav(landing, "2.0.0")
        text = landing.read_text()
        self.assertEqual(text.count('href="/caravel/versions/"'), 1)
        for link in ('/caravel/v1/"', '/caravel/v1/webapp/installer/"'):
            self.assertIn(link, text)
        archive = self.put(self.stage, "v1/index.html", "<main>1.x</main>")
        default_routes.add_archive_note(archive, "1.2.2", "2.0.0")
        default_routes.add_archive_note(archive, "1.2.2", "2.0.0")
        self.assertEqual(archive.read_text().count('id="archive-note"'), 1)
        with self.assertRaises(ValueError):
            default_routes.add_archive_note(self.put(self.stage, "bad.html", "none"), "1.2.2", "2.0.0")


if __name__ == "__main__":
    unittest.main()
