#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""The tutorials: registry, Markdown renderer, images, the README banner and the generated overview, with disposable fixtures. No device, no deployment."""
import json
from pathlib import Path
import re
import struct
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "web"))
import make_site
import tutorial_pages as tp

TUT = ROOT / "docs/tutorials"


class TutorialPagesTest(unittest.TestCase):
    def setUp(self):
        self.data = tp.load_topics(ROOT)
        self.look = make_site.look_css((ROOT / "web/index_pkg.html").read_text())

    def test_registry_has_every_topic_of_the_agreed_structure(self):
        ids = [t["id"] for t in self.data["topics"]]
        self.assertEqual(ids, ["start-here", "basics", "analog", "phys", "sem", "hades", "drone", "ensemble", "seq-arp", "capture", "home", "harmony", "elastic-first-steps", "elastic-linked-springs", "elastic-ambient-recipes", "filter-fx", "midi-sync", "help"])
        self.assertEqual([t["num"] for t in self.data["topics"]], ["1", "2", "3.1", "3.2", "3.3", "3.4", "3.5", "3.6", "4", "4.1", "5", "6", "6.1", "6.2", "6.3", "7", "8", "9"])
        previews = [t for t in self.data["topics"] if t.get("preview")]
        self.assertEqual(previews, [])  # 0.13.0 is a full release, not a preview
        shots = [t for t in self.data["topics"] if t["id"].startswith("elastic-")]
        self.assertEqual([t["thumb"] for t in shots], ["one-move.png", "one-lfo.png", "one-capture.png"])
        self.assertTrue(all(t["status"] == "ready" for t in shots))
        self.assertEqual([t["title"] for t in self.data["topics"] if t["group"] == "engines"],
                         ["ANALOG", "PHYS", "SEM", "HADES", "DRONE", "ENSEMBLE"])
        self.assertEqual([t["md"] for t in self.data["topics"] if t["id"] in ("analog", "phys", "capture")],
                         ["engine-analog.md", "engine-phys.md", "capture.md"])
        for t in self.data["topics"]:
            self.assertTrue(t["tagline"].endswith(".") and t["minutes"] > 0)

    def test_ready_pages_have_the_agreed_parts_and_only_known_images_and_links(self):
        self.assertEqual(tp.check_source(ROOT)["version"], self.data["version"])
        for t in self.data["topics"]:
            if t["status"] != "ready":
                continue
            title, lead, sixty, sections = tp.parse_page((TUT / t["md"]).read_text(encoding="utf-8"), self.data)
            self.assertTrue(title and lead and sixty.startswith('<aside class="sixty"><h2>In 60 seconds</h2>'), t["id"])
            self.assertNotIn("In 60 seconds</strong>", sixty)          # the title is the box's heading, not repeated in its text
            self.assertGreaterEqual(len([n for n, *_ in sections if n]), 3, t["id"])
            self.assertTrue(all(t["status"] == "ready" for t in self.data["topics"]))

    def test_screens_are_firmware_frames_and_drawings_are_self_contained(self):
        for path in sorted((TUT / "img").glob("start-*.png")) + sorted((TUT / "img").glob("card-*.png")):
            raw = path.read_bytes()
            self.assertEqual((raw[:8], struct.unpack(">II", raw[16:24])), (b"\x89PNG\r\n\x1a\n", (240, 240)), path.name)
        for path in sorted((TUT / "img").glob("device-*.svg")):
            svg = path.read_text(encoding="utf-8")
            self.assertTrue(svg.startswith("<svg") and "<script" not in svg and "http://" not in svg.replace("http://www.w3.org/2000/svg", ""), path.name)
            self.assertNotIn('href="http', svg)
            # no run of base64 that the publication check would read as a key (AKIA/ASIA plus 16 characters, tokens)
            self.assertIsNone(re.search(r"(?:AKIA|ASIA)[0-9A-Z]{16}|gh[pousr]_[A-Za-z0-9]{20,}|sk-[A-Za-z0-9_-]{20,}|xox[baprs]-[A-Za-z0-9-]{20,}", svg, re.IGNORECASE), path.name)
        for path in sorted((TUT / "img").glob("card-elastic-*.svg")):
            svg = path.read_text(encoding="utf-8")
            self.assertTrue(svg.startswith("<svg") and 'width="240" height="240"' in svg, path.name)
            self.assertIn("concept preview", svg.lower(), path.name)
            self.assertIn("not a firmware screenshot", svg, path.name)
            self.assertNotIn("<script", svg.lower(), path.name)
            self.assertNotIn('href="http', svg, path.name)
        self.assertEqual(len(list((TUT / "img").glob("card-elastic-*.svg"))), 3)
        banner = (TUT / "img" / self.data["banner"]).read_bytes()
        self.assertEqual(struct.unpack(">II", banner[16:24]), (1600, 440))

    def test_every_screen_a_page_uses_is_a_240_square_firmware_frame(self):
        seen = set()
        for t in self.data["topics"]:
            if t["status"] == "ready":
                seen |= set(re.findall(r"\]\(img/([^)\s]+\.png)\)", (TUT / t["md"]).read_text(encoding="utf-8")))
        self.assertEqual(len(seen), 15)  # the one-*.png renderer screens the lessons use (2.1 added PROGRESSION)
        for name in sorted(seen):
            raw = (TUT / "img" / name).read_bytes()
            self.assertEqual((raw[:8], struct.unpack(">II", raw[16:24])), (b"\x89PNG\r\n\x1a\n", (240, 240)), name)

    def test_sound_examples_are_labelled_native_renders_and_match_their_manifest(self):
        import hashlib
        manifest = json.loads((ROOT / "docs/audio/tutorials.json").read_text())
        self.assertIn("not a recording of an FM-1", manifest["origin"])
        by_file = {c["file"]: c for c in manifest["clips"]}
        used = tp.used_audio(self.data, ROOT)
        self.assertTrue(set(used).issubset(by_file))  # 1.x guides need not reuse Classic example audio
        self.assertGreaterEqual(len(by_file), 16)  # archived native-DSP audio manifest remains intact
        for name, clip in by_file.items():
            path = ROOT / "docs/audio/tutorials" / name
            self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(), clip["sha256"], name)
            self.assertTrue(path.read_bytes()[:3] in (b"ID3", b"\xff\xfb", b"\xff\xf3", b"\xff\xf2"), name)
            self.assertTrue(0.005 < clip["rms"] and clip["decoded_peak"] < 1.0 and 5 < clip["seconds"] < 15, name)
        for t in self.data["topics"]:                                              # a page says what kind of audio it plays
            text = (TUT / t["md"]).read_text(encoding="utf-8")
            if "[Listen:" in text:
                self.assertTrue("native DSP render" in text, t["id"])
                self.assertTrue(re.search(r"(\*\*)?not(\*\*)? a recording of an FM-1", text) is not None, t["id"])

    def test_markdown_conventions(self):
        text = ("# T\n\nLead.\n\n> **In 60 seconds**\n>\n> 1. one\n> 2. two\n\n## 1. Step\n\nPress `SEQ` and read [start](start-here.md), [faq](../faq.md#x).\n\n"
                "> [!TIP]\n> Careful tip.\n\n![Diagram: the front](img/device-controls.svg)\n\n![A screen](img/start-home.png)\n\n## Plain\n\n- a\n- b\n")
        title, lead, sixty, sections = tp.parse_page(text, self.data)
        self.assertEqual(title, "T")
        self.assertIn("<ol><li>one</li><li>two</li></ol>", sixty)
        num, heading, body, figs = sections[0]
        self.assertEqual((num, heading), ("1", "Step"))
        self.assertIn("<code>SEQ</code>", body)
        self.assertIn('href="../start-here/"', body)                                   # a ready topic: its site page
        self.assertIn('href="https://github.com/bonszaimusic/caravel/blob/main/docs/faq.md#x"', body)   # any other file: GitHub
        self.assertIn('<aside class="callout tip"><strong>Tip</strong>', body)
        self.assertEqual([k for k, _ in figs], ["device", "screen"])
        self.assertIn('src="../img/start-home.png" width="240" height="240"', figs[1][1])
        self.assertIsNone(sections[1][0])

    def test_site_pages_overview_and_pill(self):
        with tempfile.TemporaryDirectory() as temp:
            site = Path(temp)
            tp.add_tutorials(site, self.look, make_site.SHIP_PATH, "1.0.0", ROOT)
            overview = (site / "tutorials/index.html").read_text()
            self.assertIn('<span class="pill">v1.0.0</span>', overview)
            self.assertEqual(overview.count("<article class=\"card"), len(self.data["topics"]))
            self.assertNotIn("IN PREPARATION", overview)
            self.assertIn('href="elastic-first-steps/"', overview)
            self.assertIn('href="elastic-linked-springs/"', overview)
            self.assertIn('href="elastic-ambient-recipes/"', overview)
            self.assertNotIn("0.13.0 PREVIEW", overview)
            self.assertIn("img/one-move.png", overview)
            self.assertIn("img/one-lfo.png", overview)
            self.assertIn("img/one-capture.png", overview)
            for slug in ("elastic-first-steps", "elastic-linked-springs", "elastic-ambient-recipes"):
                preview_page = (site / "tutorials" / slug / "index.html").read_text()
                self.assertIn("REAL FIRMWARE SCREENS", preview_page)
                self.assertIn('id="step-1"', preview_page)
                self.assertIn('href="../home/"', preview_page)
            for t in self.data["topics"]:
                self.assertIn(t["title"], overview)
            for slug in ("analog", "phys", "capture"):
                self.assertIn(f'href="{slug}/"', overview)
                self.assertTrue((site / "tutorials" / slug / "index.html").is_file())
            self.assertIn('href="start-here/"', overview)
            self.assertIn("img/device-hero.svg", overview)
            page = (site / "tutorials/start-here/index.html").read_text()
            self.assertIn('<span class="pill">v1.0.0</span>', page)
            self.assertIn('id="step-1"', page)
            self.assertIn("../firmware/caravel-1.0.0-source.tar.gz", page)
            self.assertEqual(page, (tp.topic_page(self.data["topics"][0], self.data, self.look, make_site.SHIP_PATH, "1.0.0", ROOT)))
            for name in tp.used_images(self.data, ROOT):
                self.assertTrue((site / "tutorials/img" / name).is_file(), name)
            for name in tp.used_audio(self.data, ROOT):
                self.assertTrue((site / "tutorials/audio" / name).is_file(), name)
            sem = (site / "tutorials/sem/index.html").read_text()
            self.assertIn("SEM in Caravel 2.1", sem)
            self.assertIn("CUT", sem)
            self.assertNotIn('<audio controls preload=', sem)  # this 1.x lesson links no audio
            for slug in ("analog", "phys", "capture"):
                lesson = (site / "tutorials" / slug / "index.html").read_text()
                self.assertIn("v1.0.0", lesson)
                self.assertIn('id="step-1"', lesson)

    def test_generated_overview_readme_is_current_and_linked_at_the_top_of_the_readme(self):
        self.assertEqual((TUT / "README.md").read_text(encoding="utf-8"), tp.readme_text(self.data))
        overview = (TUT / "README.md").read_text(encoding="utf-8")
        self.assertIn("elastic-first-steps.md", overview)
        self.assertIn("elastic-linked-springs.md", overview)
        self.assertIn("elastic-ambient-recipes.md", overview)
        self.assertIn("Firmware display: ELASTIC", overview)
        # Existing public lessons remain linked; no migration/deletion is needed.
        self.assertIn("tutorials/stasis/", overview)
        self.assertIn("tutorials/random-morph-journey/", overview)
        readme = (ROOT / "README.md").read_text(encoding="utf-8")
        # Website, installer, emulator and manual come first, then the three install steps (owner 2026-12-19).
        top = "\n".join(readme.splitlines()[:10])
        site = "https://bonszaimusic.github.io/caravel/"
        self.assertIn("(%s)" % site, "\n".join(readme.splitlines()[:5]))
        for page in ("webapp/installer/", "emulator/", "manual/"):
            self.assertIn("(%s%s)" % (site, page), top)
        self.assertIn("## Install", readme.splitlines()[10:14])
        # The manual replaced the guides (owner 2026-12-10): no Tutorials entry, the text links point into the manual.
        self.assertNotIn("[Tutorials](docs/tutorials/README.md)", top)
        self.assertIn("> **Archive: the [Caravel manual](https://bonszaimusic.github.io/caravel/manual/) replaces these guides.**",
                      "\n".join(overview.splitlines()[:6]))
        self.assertIn("releases/tag/v2.5.0", readme)
        self.assertNotIn("/caravel/v1/", top)
        self.assertNotIn("/caravel/classic/", readme)      # Classic left the README (owner 2026-12-19)
        self.assertNotIn("docs/tutorials/start-here.md", readme)
        self.assertIn("[First steps](https://bonszaimusic.github.io/caravel/manual/first-steps/)", readme)
        for url in re.findall(r'(?:src|href)="(docs/[^"]+)"', (ROOT / "README.md").read_text(encoding="utf-8")):
            self.assertTrue((ROOT / url).is_file(), url)


if __name__ == "__main__":
    unittest.main(verbosity=2)
