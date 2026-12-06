#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""Pages job planning: version rules, pins, release inventory parsing and invariants of the workflow file."""
import json
import pathlib
import re
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "web"))
import download_release
import pages_plan

PINS = ROOT / "web/pages_pins.json"
WORKFLOW = ROOT / ".github/workflows/pages.yml"
SHA = "a" * 64


class PlanTests(unittest.TestCase):
    def pins(self):
        return pages_plan.load_pins(PINS)

    def test_a_2x_release_is_planned_with_its_pins(self):
        plan = pages_plan.plan("2.0.0", self.pins())
        self.assertEqual((plan["VER"], plan["RELEASE_TAG"], plan["EMU_VERSION"]), ("2.0.0", "v2.0.0", "v2.0.0"))
        self.assertRegex(plan["DOCS_COMMIT"], r"[0-9a-f]{40}")
        self.assertEqual((plan["LEGACY_VER"], plan["LEGACY_TAG"]), ("1.2.2", "v1.2.2"))

    def test_a_release_without_a_docs_pin_uses_its_own_tag(self):
        self.assertEqual(pages_plan.plan("2.1.0", self.pins())["DOCS_COMMIT"], "")

    def test_old_generations_never_become_the_default(self):
        for version in ("1.2.2", "1.0.0", "0.13.0", "0.6.0"):
            with self.assertRaisesRegex(ValueError, "default site is the current 2.x line"):
                pages_plan.plan(version, self.pins())
        for version in ("", "2", "v2.0.0", "2.0.0.1", "x.y.z", "2.0.0; rm"):
            with self.assertRaises(ValueError):
                pages_plan.plan(version, self.pins())

    def test_pins_are_validated(self):
        with tempfile.TemporaryDirectory() as temp:
            path = pathlib.Path(temp) / "pins.json"
            good = json.loads(PINS.read_text())
            for broken in ({**good, "schema": 2}, {**good, "legacy": {**good["legacy"], "tag": "v1.0.0"}},
                           {**good, "legacy": {**good["legacy"], "commit": "abc"}},
                           {**good, "legacy": {**good["legacy"], "version": "2.0.0", "tag": "v2.0.0"}},
                           {**good, "docs": {"2.0.0": "short"}}, {**good, "docs": {"1.2.2": "a" * 40}}):
                path.write_text(json.dumps(broken))
                with self.assertRaises(ValueError):
                    pages_plan.load_pins(path)

    def test_the_legacy_pin_is_the_documented_1x_release(self):
        legacy = self.pins()["legacy"]
        self.assertEqual((legacy["version"], legacy["commit"]), ("1.2.2", "6b7b9774d7e9f5eda04d19e99f86a6f32de73dd6"))


class InventoryTests(unittest.TestCase):
    def test_parse_flat_manifest(self):
        text = f"{SHA}  caravel-2.0.0.fwsc\n{SHA}  NOTICE\n".encode()
        self.assertEqual(download_release.inventory(text), ["caravel-2.0.0.fwsc", "NOTICE"])

    def test_reject_unsafe_manifests(self):
        for text in (b"", f"{SHA} a\n".encode(), f"{SHA}  ../x\n".encode(), f"{SHA}  /abs\n".encode(),
                     f"{SHA}  a\n{SHA}  a\n".encode(), f"{SHA}  SHA256SUMS\n".encode(), f"{SHA}  a".encode()):
            with self.assertRaises(ValueError):
                download_release.inventory(text)


class WorkflowTests(unittest.TestCase):
    def setUp(self):
        self.text = WORKFLOW.read_text(encoding="utf-8")

    def test_no_push_trigger_and_a_build_only_dispatch(self):
        triggers = self.text.split("\npermissions:")[0]
        self.assertNotRegex(triggers, r"(?m)^  push:")
        self.assertRegex(triggers, r"(?m)^  release:")
        self.assertRegex(triggers, r"(?m)^  workflow_dispatch:")
        self.assertIn("deploy:", triggers)
        for step in ("configure-pages", "upload-pages-artifact", "deploy-pages"):
            at = self.text.index(step)
            block = self.text[at - 120:at + 120]
            self.assertIn("inputs.deploy", block, step + " must honour the build-only mode")

    def test_old_tags_are_never_built_with_main_tooling(self):
        self.assertNotIn("startsWith(env.VER", self.text)
        self.assertNotIn("academy_overlay.py --tag-tree . --main-tree build/site-content", self.text)
        self.assertNotIn("build/site-content/web/emu/build.sh", self.text)
        self.assertIn("pages_plan.py", self.text)
        self.assertIn("web/pages_site.sh", self.text)
        # both tags are checked out into their own directories: the composition scripts come from main, the builds from the tags
        self.assertIn("path: build/current", self.text)
        self.assertIn("path: build/legacy", self.text)

    def test_the_legacy_tag_is_pinned_and_checked(self):
        self.assertIn("LEGACY_COMMIT", self.text)
        self.assertRegex(self.text, r"git -C build/legacy rev-parse HEAD")

    def test_every_script_the_workflow_calls_exists(self):
        for name in sorted(set(re.findall(r"web/[a-z0-9_]+\.(?:py|sh|mjs)", self.text))):
            self.assertTrue((ROOT / name).is_file(), name)


if __name__ == "__main__":
    unittest.main()
