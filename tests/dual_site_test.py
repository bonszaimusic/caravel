#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""The composed site: 2.x at the root, the 1.x archive, no 0.x (synthetic sites, no SDK/network)."""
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
import installer_texts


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


class CurrentLineTests(SiteFixtures):
    """2.x at the default URLs, 1.x as the /v1/ archive, 0.x retired."""

    def pair(self):
        v1, current = self.site("1.2.2"), self.site("2.0.0")
        (v1 / "tutorials/old-only").mkdir()
        (v1 / "tutorials/old-only/index.html").write_text("only in 1.x")
        (v1 / "emulator/academy-receipt.json").write_text("{}")
        return v1, current

    def run_current(self, v1, current, out):
        with patch.object(dual_site, "verify_generation_behavior", return_value={"result": "PASS"}):
            dual_site.build_current(v1, current, out)

    def test_current_is_default_and_v1_is_archive(self):
        v1, current = self.pair()
        out = self.root / "result"
        self.run_current(v1, current, out)
        for name in ("emulator/felucca.wasm", "webapp/installer/index.html", "firmware/SHA256SUMS"):
            self.assertEqual((out / name).read_bytes(), (current / name).read_bytes())
            self.assertEqual((out / "v1" / name).read_bytes(), (v1 / name).read_bytes())
        self.assertIn("v2.0.0", (out / "index.html").read_text())
        self.assertIn('href="/caravel/v1/webapp/installer/"', (out / "index.html").read_text())   # recovery installer lives in the archive
        self.assertIn('id="archive-note"', (out / "v1/index.html").read_text())
        self.assertIn("Caravel 1.2.2", (out / "v1/index.html").read_text())
        versions = json.loads((out / "versions.json").read_text())
        self.assertEqual({k: v["version"] for k, v in versions.items()}, {"default": "2.0.0", "v1": "1.2.2"})
        chooser = (out / "versions/index.html").read_text()
        for needle in ('<base href="/caravel/">', 'href="v1/"', 'href="./"', "Caravel 2.0.0", "Caravel 1.2.2"):
            self.assertIn(needle, chooser)

    def test_classic_is_gone_and_its_urls_lead_to_the_site(self):
        v1, current = self.pair()
        out = self.root / "result"
        self.run_current(v1, current, out)
        for path in ("index.html", "versions/index.html"):
            self.assertNotRegex((out / path).read_text(), r"(?i)classic|0\.13")
        self.assertEqual(list(out.rglob("*0.13.0*")), [])
        for old, target in (("classic", "/caravel/"), ("0.13/webapp/installer", "/caravel/webapp/installer/"),
                            ("tutorials/drone", "/caravel/manual/drone/"), ("sounds", "/caravel/manual/")):
            self.assertIn('url=%s"' % target, (out / old / "index.html").read_text())
        # only small redirect pages are left below the old addresses
        for old in ("classic", "0.13"):
            self.assertTrue(all(p.name == "index.html" and p.stat().st_size < 600 for p in (out / old).rglob("*") if p.is_file()))

    def test_a_link_to_the_retired_site_is_refused(self):
        v1, current = self.pair()
        page = current / "tutorials/a/index.html"
        for link in ('<a href="/caravel/0.13/">x</a>', '<a href="classic/">x</a>', '<a href="https://bonszaimusic.github.io/caravel/classic/emulator/">x</a>'):
            page.write_text(link)
            with self.assertRaisesRegex(ValueError, "retired 0.x site"):
                self.run_current(v1, current, self.root / "out")

    def test_the_archive_installer_loses_the_classic_return(self):
        v1, current = self.pair()
        path = v1 / "webapp/installer/index.html"
        template = (ROOT / "web/index_pkg.html").read_text(encoding="utf-8")
        path.write_text(path.read_text().split("<", 1)[0] + template, encoding="utf-8")
        out = self.root / "result"
        self.run_current(v1, current, out)
        archived = (out / "v1/webapp/installer/index.html").read_text(encoding="utf-8")
        self.assertNotIn("classic-go", archived)
        self.assertIn('id="brk-understand"', archived)      # the rest of the archived page is unchanged

    def test_old_root_urls_of_1x_keep_working(self):
        v1, current = self.pair()
        out = self.root / "result"
        self.run_current(v1, current, out)
        self.assertEqual((out / "firmware/caravel-1.2.2.fwsc").read_bytes(), (v1 / "firmware/caravel-1.2.2.fwsc").read_bytes())
        self.assertIn("/caravel/v1/tutorials/old-only/", (out / "tutorials/old-only/index.html").read_text())
        self.assertIn("location.search+location.hash", (out / "tutorials/old-only/index.html").read_text())
        # a v1 runtime file that only the archive has is NOT copied into the current emulator directory
        self.assertFalse((out / "emulator/academy-receipt.json").exists())
        self.assertTrue((out / "v1/emulator/academy-receipt.json").is_file())
        self.assertEqual((out / "tutorials/a/index.html").read_text(), "deep link 2.0.0")
        self.assertEqual((out / "v1/tutorials/a/index.html").read_text(), "deep link 1.2.2")

    def test_v1_absolute_links_stay_in_the_archive(self):
        v1, current = self.pair()
        (v1 / "tutorials/a/index.html").write_text('<a href="%stutorials/">t</a> <a href="/caravel/emulator/">e</a>' % dual_site.SITE_ORIGIN)
        out = self.root / "result"
        self.run_current(v1, current, out)
        self.assertEqual((out / "v1/tutorials/a/index.html").read_text(),
                         '<a href="%sv1/tutorials/">t</a> <a href="/caravel/v1/emulator/">e</a>' % dual_site.SITE_ORIGIN)

    def test_inputs_are_checked_for_their_generation(self):
        v1, current = self.pair()
        with self.assertRaisesRegex(ValueError, "1.x site"):
            self.run_current(current, current, self.root / "a")
        with self.assertRaisesRegex(ValueError, "2.x site"):
            self.run_current(v1, v1, self.root / "b")

    def test_refuse_wrong_hash_preview_and_links(self):
        v1, current = self.pair()
        installer = current / "webapp/installer/index.html"
        raw = installer.read_text()
        for invalid in (raw.replace('"sha256": "', '"sha256": "bad'),
                        raw.replace('"release_verified": true', '"release_verified": false'),
                        raw + "local preview"):
            self.assertNotEqual(invalid, raw)
            installer.write_text(invalid)
            with self.assertRaises(ValueError):
                self.run_current(v1, current, self.root / "out")
        installer.write_text(raw)
        current.joinpath("tutorials", "evil").symlink_to(current / "emulator", target_is_directory=True)
        with self.assertRaises(ValueError):
            self.run_current(v1, current, self.root / "out")

    def refused(self, path, v1, current, invalids):
        original = path.read_text(encoding="utf-8")
        for invalid in invalids(original):
            self.assertNotEqual(invalid, original)
            path.write_text(invalid, encoding="utf-8")
            with self.assertRaises(ValueError):
                self.run_current(v1, current, self.root / "out")
        path.write_text(original, encoding="utf-8")

    def test_the_guard_with_checkboxes_is_complete_or_refused(self):
        v1, current = self.pair()
        for site in (v1, current):
            self.refused(site / "webapp/installer/index.html", v1, current, lambda text: (
                text.replace('"breaking": true', '"breaking": false'),
                text.replace('id="brk-understand"', 'id="deleted-understand"'),
                text.replace('id="brk-backup"', 'id="deleted-backup"'),
                text.replace('!brkReady()', 'false'),
                text.replace(' && $("brk-backup").checked', ''),
                text.replace('.checked &&', '.checked ||'),
                text.replace("const brkReady = () =>", "const noGuard = () =>"),
                text.replace('await up.install(image, meta.product, step)', 'await blockedInstall(image)')))

    def test_the_page_without_checkboxes_keeps_backup_and_question(self):
        v1, current = self.pair()
        path = current / "webapp/installer/index.html"
        template = (ROOT / "web/index_pkg.html").read_text(encoding="utf-8")
        path.write_text(path.read_text().split("<", 1)[0] + installer_texts.rewrite(template, "2.0.0"), encoding="utf-8")
        self.run_current(v1, current, self.root / "good")
        self.refused(path, v1, current, lambda text: (
            text.replace('"breaking": true', '"breaking": false'),
            text.replace("await captureBackup(", "await noBackup("),
            text.replace('if (!confirm(t("brkConfirm")))', 'if (false)'),
            text.replace("disabled = on || !image;", "disabled = on;"),
            text.replace("if (writing || !image) return;", "")))

    def test_safety_is_not_based_on_a_text_marker(self):
        v1, current = self.pair()
        path = current / "webapp/installer/index.html"
        path.write_text(path.read_text().replace("FORMAT 2", "NEXT FORMAT"))
        self.run_current(v1, current, self.root / "out")

    def test_generation_behavior_is_not_replaced_by_keywords(self):
        v1, current = self.pair()
        with self.assertRaisesRegex(ValueError, "generation behavior"):
            dual_site.build_current(v1, current, self.root / "out")

    def test_refuse_overwrite_and_overlap(self):
        v1, current = self.pair()
        existing = self.root / "existing"
        existing.mkdir()
        for out in (existing, current / "inside"):
            with self.assertRaises(ValueError):
                self.run_current(v1, current, out)


if __name__ == "__main__":
    unittest.main()
