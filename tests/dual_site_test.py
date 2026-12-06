#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""Standalone dual-generation static-site isolation tests (no SDK/network)."""
import hashlib
import json
import pathlib
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "web"))
import dual_site
import frozen_classic


class SiteFixtures(unittest.TestCase):
    """Synthetic sites; no test methods of its own."""
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = pathlib.Path(self.temp.name)

    def site(self, version):
        root = self.root / ("source-" + version)
        for p in ("webapp/installer", "webapp/editor", "emulator", "tutorials/a",
                  "performance", "firmware"):
            (root / p).mkdir(parents=True, exist_ok=True)
        payload = b"release fwsc " + version.encode()
        digest = hashlib.sha256(payload).hexdigest()
        fw = f"caravel-{version}.fwsc"
        (root / "firmware" / fw).write_bytes(payload)
        (root / "firmware/SHA256SUMS").write_text(f"{digest}  {fw}\n")
        (root / "index.html").write_text(f'<main><span class="pill">v{version}</span></main>')
        inst = {"version": version, "pkg": "../../firmware/" + fw, "sha256": digest,
                "size": len(payload), "release_verified": True}
        if not version.startswith("0."):
            inst["breaking"] = True
        # This is the actual 1.x HTML/JS template, not a made-up string marker.
        # Only generated package metadata is synthetic in this test harness.
        extra = (ROOT / "tests/fixtures/installer_1x_guard.html").read_text(encoding="utf-8") if not version.startswith("0.") else ""
        (root / "webapp/installer/index.html").write_text(json.dumps(inst) + extra)
        (root / "webapp/editor/index.html").write_text("editor " + version)
        (root / "emulator/index.html").write_text(f'<small class="version">v{version}</small>')
        (root / "emulator/felucca.wasm").write_bytes(b"\x00asm\x01\x00\x00\x00" + version.encode())
        (root / "tutorials/index.html").write_text("docs " + version)
        (root / "tutorials/a/index.html").write_text("deep link " + version)
        (root / "performance/data.zip").write_bytes(version.encode())
        (root / "previously-unlisted.txt").write_bytes(b"preserve old root downloads")
        return root

    def manifest(self, old):
        # Pin the synthetic fixture exactly; production always uses the checked-in inventory.
        manifest = self.root / "fixture-manifest.json"
        files = [{"path": p.relative_to(old).as_posix(), "size": p.stat().st_size,
                  "sha256": hashlib.sha256(p.read_bytes()).hexdigest()}
                 for p in old.rglob("*") if p.is_file() and not p.is_symlink()]
        manifest.write_text(json.dumps({"schema_version": 1, "version": "0.13.0",
                            "source_commit": frozen_classic.COMMIT, "files": files}))
        return manifest

    def build(self, old, new, out):
        dual_site.build(old, new, out, self.manifest(old))

    def build_current(self, old, v1, current, out):
        dual_site.build_current(old, v1, current, out, self.manifest(old))


class DualSiteTests(SiteFixtures):
    def test_classic_only_keeps_legacy_links(self):
        source = self.site("0.13.0")
        out = self.root / "site"
        self.build(source, None, out)
        self.assertIn("IN DEVELOPMENT", (out / "index.html").read_text())
        self.assertIn("Default links continue to serve Classic 0.13.0", (out / "index.html").read_text())
        self.assertNotIn("serve current Caravel 1.x", (out / "index.html").read_text())
        self.assertIn("nicht mehr gepflegt", (out / "index.html").read_text())
        for p in source.rglob("*"):
            if p.is_file():
                name = p.relative_to(source)
                target = "release.html" if str(name) == "index.html" else name
                self.assertEqual(p.read_bytes(), (out / "classic" / target).read_bytes())
                if str(name) != "index.html":
                    self.assertEqual(p.read_bytes(), (out / name).read_bytes())
        self.assertIn("NO LONGER MAINTAINED", (out / "index.html").read_text())
        self.assertNotIn("no longer maintained", (source / "index.html").read_text())
        self.assertFalse((out / "v1").exists())
        self.assertIn("nicht mehr gepflegt", (out / "classic/index.html").read_text())
        for name in ("emulator/felucca.wasm", "webapp/installer/index.html",
                     "tutorials/a/index.html", "performance/data.zip", "firmware/caravel-0.13.0.fwsc"):
            original = (source / name).read_bytes()
            self.assertEqual(original, (out / name).read_bytes())
            self.assertEqual(original, (out / "classic" / name).read_bytes())
        versions = json.loads((out / "versions.json").read_text())
        self.assertIsNone(versions["v1"])
        self.assertEqual(versions["default"]["version"], "0.13.0")
        self.assertEqual(versions["0.13"]["path"], "0.13/")
        self.assertEqual((out / "0.13/emulator/felucca.wasm").read_bytes(),
                         (source / "emulator/felucca.wasm").read_bytes())
        self.assertIn('<base href="/caravel/">', (out / "versions/index.html").read_text())

    def test_two_versions_isolate_and_rewrite_modern_links(self):
        old, new = self.site("0.13.0"), self.site("1.0.0")
        # Model an old-only HTML deep link and a version-unique legacy file.
        # The generic site() fixture normally creates both in each generation.
        (new / "tutorials/a/index.html").unlink()
        (new / "previously-unlisted.txt").unlink()
        url = dual_site.SITE_ORIGIN + "tutorials/"
        (new / "tutorials/index.html").write_text('<a href="' + url + '">Docs</a>')
        out = self.root / "result"
        # This test covers composition only. Real behavior is checked against
        # the complete 1.x site by check_generation_site.mjs, not a dummy HTML fixture.
        with patch.object(dual_site, "verify_generation_behavior", return_value={"result":"PASS"}):
            self.build(old, new, out)
        self.assertIn('href="/caravel/versions/"', (out / "index.html").read_text())
        self.assertIn('<base href="/caravel/">', (out / "versions/index.html").read_text())
        self.assertIn('href="v1/"', (out / "versions/index.html").read_text())
        self.assertIn('href="0.13/"', (out / "versions/index.html").read_text())
        self.assertIn("serve current Caravel 1.x", (out / "versions/index.html").read_text())
        self.assertIn("/caravel/v1/tutorials/", (out / "v1/tutorials/index.html").read_text())
        self.assertIn('/caravel/tutorials/', (out / "tutorials/index.html").read_text())
        self.assertEqual((out / "emulator/felucca.wasm").read_bytes(),
                         (out / "v1/emulator/felucca.wasm").read_bytes())
        self.assertEqual((out / "webapp/installer/index.html").read_bytes(),
                         (new / "webapp/installer/index.html").read_bytes())
        self.assertEqual((out / "webapp/editor/index.html").read_bytes(),
                         (new / "webapp/editor/index.html").read_bytes())
        self.assertEqual((out / "tutorials/index.html").read_bytes(),
                         (new / "tutorials/index.html").read_bytes())
        self.assertNotEqual((out / "emulator/felucca.wasm").read_bytes(),
                            (out / "classic/emulator/felucca.wasm").read_bytes())
        self.assertEqual((out / "classic/emulator/felucca.wasm").read_bytes(),
                         (out / "0.13/emulator/felucca.wasm").read_bytes())
        self.assertEqual((out / "classic/firmware/caravel-0.13.0.fwsc").read_bytes(),
                         (out / "0.13/firmware/caravel-0.13.0.fwsc").read_bytes())
        self.assertEqual((out / "firmware/caravel-0.13.0.fwsc").read_bytes(),
                         (old / "firmware/caravel-0.13.0.fwsc").read_bytes())
        self.assertEqual((out / "firmware/SHA256SUMS").read_bytes(),
                         (new / "firmware/SHA256SUMS").read_bytes())
        self.assertEqual((out / "0.13/firmware/SHA256SUMS").read_bytes(),
                         (old / "firmware/SHA256SUMS").read_bytes())
        # A Classic-only tutorial deep link never silently runs an obsolete
        # page with 1.x assets at the default path.
        self.assertIn('/caravel/0.13/tutorials/a/', (out / "tutorials/a/index.html").read_text())
        self.assertIn('location.search+location.hash', (out / "tutorials/a/index.html").read_text())
        self.assertEqual((out / "tutorials/a/index.html").read_text().count('location.replace'), 1)
        self.assertEqual((out / "previously-unlisted.txt").read_bytes(),
                         (old / "previously-unlisted.txt").read_bytes())
        versions = json.loads((out / "versions.json").read_text())
        self.assertEqual(versions["v1"]["version"], "1.0.0")
        self.assertEqual(versions["default"]["version"], "1.0.0")
        self.assertEqual(versions["0.13"]["version"], "0.13.0")

    def test_refuse_wrong_hash_preview_and_version(self):
        old = self.site("0.13.0")
        installer = old / "webapp/installer/index.html"
        raw = installer.read_text()
        for invalid in (raw.replace('"sha256": "', '"sha256": "bad'),
                        raw.replace('"release_verified": true', '"release_verified": false'),
                        raw.replace('"version": "0.13.0"', '"version": "1.0.0"')):
            installer.write_text(invalid)
            with self.assertRaises(ValueError):
                self.build(old, None, self.root / "out")
        installer.write_text(raw)
        old.joinpath("tutorials", "evil").symlink_to(old / "emulator", target_is_directory=True)
        with self.assertRaises(ValueError):
            self.build(old, None, self.root / "out")

    def test_refuse_missing_1x_safety_disclosure(self):
        old, new = self.site("0.13.0"), self.site("1.0.0")
        inst = new / "webapp/installer/index.html"
        inst.write_text(inst.read_text().replace("const brkReady = () =>", "const noGuard = () =>"))
        with self.assertRaises(ValueError):
            self.build(old, new, self.root / "out")

    def test_keywords_cannot_replace_generation_behavior(self):
        old, new = self.site("0.13.0"), self.site("1.0.0")
        with self.assertRaisesRegex(ValueError, "generation behavior"):
            self.build(old, new, self.root / "out")

    def test_v1_refuses_disabled_acknowledgements(self):
        old, modern = self.site("0.13.0"), self.site("1.0.0")
        path = modern / "webapp/installer/index.html"
        original = path.read_text()
        for invalid in (
            original.replace('"breaking": true', '"breaking": false'),
            original.replace('id="brk-understand"', 'id="deleted-understand"'),
            original.replace('id="brk-backup"', 'id="deleted-backup"'),
            original.replace('!brkReady()', 'false'),
            original.replace(' && $("brk-backup").checked', ''),
            original.replace('.checked &&', '.checked ||'),
            original.replace('await up.install(image, meta.product, step)', 'await blockedInstall(image)'),
        ):
            self.assertNotEqual(invalid, original)
            path.write_text(invalid)
            with patch.object(dual_site, "verify_generation_behavior", return_value={"result":"PASS"}):
                with self.assertRaises(ValueError):
                    self.build(old, modern, self.root / "out")
        path.write_text(original)

    def test_v1_safety_not_based_on_text_marker(self):
        old, modern = self.site("0.13.0"), self.site("1.0.0")
        path = modern / "webapp/installer/index.html"
        # Safety is supplied by guard wiring, not the literal FORMAT 2 disclosure.
        path.write_text(path.read_text().replace("FORMAT 2", "NEXT FORMAT"))
        with patch.object(dual_site, "verify_generation_behavior", return_value={"result":"PASS"}):
            self.build(old, modern, self.root / "out")
        self.assertTrue((self.root / "out/v1/index.html").is_file())

    def test_refuse_overwrite_and_overlapping_paths(self):
        old = self.site("0.13.0")
        existing = self.root / "existing"
        existing.mkdir()
        for out in (existing, old / "inside"):
            with self.assertRaises(ValueError):
                self.build(old, None, out)


class CurrentLineTests(SiteFixtures):
    """2.x at the default URLs, 1.x as the /v1/ archive, frozen Classic."""

    def trio(self):
        classic, v1, current = self.site("0.13.0"), self.site("1.2.2"), self.site("2.0.0")
        (v1 / "tutorials/old-only").mkdir()
        (v1 / "tutorials/old-only/index.html").write_text("only in 1.x")
        (v1 / "emulator/academy-receipt.json").write_text("{}")
        (classic / "tutorials/classic-only").mkdir()
        (classic / "tutorials/classic-only/index.html").write_text("only in classic")
        return classic, v1, current

    def run_current(self, classic, v1, current, out):
        with patch.object(dual_site, "verify_generation_behavior", return_value={"result": "PASS"}):
            self.build_current(classic, v1, current, out)

    def test_current_is_default_v1_is_archive_classic_stays_frozen(self):
        classic, v1, current = self.trio()
        out = self.root / "result"
        self.run_current(classic, v1, current, out)
        for name in ("emulator/felucca.wasm", "webapp/installer/index.html", "firmware/SHA256SUMS"):
            self.assertEqual((out / name).read_bytes(), (current / name).read_bytes())
            self.assertEqual((out / "v1" / name).read_bytes(), (v1 / name).read_bytes())
        self.assertEqual((out / "classic/firmware/caravel-0.13.0.fwsc").read_bytes(),
                         (classic / "firmware/caravel-0.13.0.fwsc").read_bytes())
        self.assertEqual((out / "0.13/emulator/felucca.wasm").read_bytes(), (classic / "emulator/felucca.wasm").read_bytes())
        self.assertIn("v2.0.0", (out / "index.html").read_text())
        self.assertIn('href="/caravel/v1/webapp/installer/"', (out / "index.html").read_text())   # recovery installer lives in the archive
        self.assertIn('href="/caravel/0.13/"', (out / "index.html").read_text())
        self.assertIn('id="archive-note"', (out / "v1/index.html").read_text())
        self.assertIn("Caravel 1.2.2", (out / "v1/index.html").read_text())
        self.assertNotIn("archive-note", (out / "classic/index.html").read_text())
        versions = json.loads((out / "versions.json").read_text())
        self.assertEqual((versions["default"]["version"], versions["v1"]["version"], versions["0.13"]["version"]),
                         ("2.0.0", "1.2.2", "0.13.0"))
        chooser = (out / "versions/index.html").read_text()
        for needle in ('<base href="/caravel/">', 'href="v1/"', 'href="0.13/"', 'href="./"', "Caravel 2.0.0", "Caravel 1.2.2"):
            self.assertIn(needle, chooser)

    def test_old_root_urls_of_both_older_generations_keep_working(self):
        classic, v1, current = self.trio()
        out = self.root / "result"
        self.run_current(classic, v1, current, out)
        # version-unique 1.x download: byte-identical at the old root path
        self.assertEqual((out / "firmware/caravel-1.2.2.fwsc").read_bytes(), (v1 / "firmware/caravel-1.2.2.fwsc").read_bytes())
        self.assertEqual((out / "firmware/caravel-0.13.0.fwsc").read_bytes(), (classic / "firmware/caravel-0.13.0.fwsc").read_bytes())
        # old-only pages redirect into their archive, query and hash kept
        self.assertIn("/caravel/v1/tutorials/old-only/", (out / "tutorials/old-only/index.html").read_text())
        self.assertIn("location.search+location.hash", (out / "tutorials/old-only/index.html").read_text())
        self.assertIn("/caravel/0.13/tutorials/classic-only/", (out / "tutorials/classic-only/index.html").read_text())
        # a v1 runtime file that only the archive has is NOT copied into the current emulator directory
        self.assertFalse((out / "emulator/academy-receipt.json").exists())
        self.assertTrue((out / "v1/emulator/academy-receipt.json").is_file())
        # shared paths mean the current release
        self.assertEqual((out / "tutorials/a/index.html").read_text(), "deep link 2.0.0")
        self.assertEqual((out / "v1/tutorials/a/index.html").read_text(), "deep link 1.2.2")

    def test_inputs_are_checked_for_their_generation(self):
        classic, v1, current = self.trio()
        with self.assertRaisesRegex(ValueError, "1.x site"):
            self.run_current(classic, current, current, self.root / "a")
        with self.assertRaisesRegex(ValueError, "2.x site"):
            self.run_current(classic, v1, v1, self.root / "b")
        installer = current / "webapp/installer/index.html"
        original = installer.read_text()
        installer.write_text(original.replace('"sha256": "', '"sha256": "bad'))
        with self.assertRaises(ValueError):
            self.run_current(classic, v1, current, self.root / "c")
        installer.write_text(original)

    def test_2x_installer_keeps_the_breaking_update_guard(self):
        classic, v1, current = self.trio()
        path = current / "webapp/installer/index.html"
        original = path.read_text()
        for invalid in (original.replace('"breaking": true', '"breaking": false'),
                        original.replace('id="brk-backup"', 'id="deleted-backup"'),
                        original.replace('!brkReady()', 'false')):
            self.assertNotEqual(invalid, original)
            path.write_text(invalid)
            with self.assertRaises(ValueError):
                self.run_current(classic, v1, current, self.root / "out")
        path.write_text(original)

    def test_generation_behavior_is_not_replaced_by_keywords(self):
        classic, v1, current = self.trio()
        with self.assertRaisesRegex(ValueError, "generation behavior"):
            self.build_current(classic, v1, current, self.root / "out")

    def test_refuse_overwrite_and_overlap(self):
        classic, v1, current = self.trio()
        existing = self.root / "existing"
        existing.mkdir()
        for out in (existing, current / "inside"):
            with self.assertRaises(ValueError):
                self.run_current(classic, v1, current, out)


if __name__ == "__main__":
    unittest.main()
