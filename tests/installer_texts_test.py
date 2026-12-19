#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""web/installer_texts.py: the 2.x installer page speaks of 2.x, the template is pinned and the guard stays intact."""
import hashlib
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "web"))
import installer_texts

BLOB = "486ed3c01d78a3e11b62010dd39ae4d8f616eaef"


def template():
    """The installer template as it stands in the tree, with the placeholders make_site.py fills, as a site page."""
    text = (ROOT / "web/index_pkg.html").read_text(encoding="utf-8")
    return text.replace("/*META*/", '{"version": "2.0.0", "breaking": true}').replace("/*LIB*/", "").replace("@VERSION@", "2.0.0")


class InstallerTextTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.site = pathlib.Path(self.temp.name)
        (self.site / "webapp/installer").mkdir(parents=True)
        self.page = self.site / installer_texts.PATH
        self.page.write_text(template(), encoding="utf-8")

    def test_the_reviewed_template_is_the_one_in_the_tree_at_release_time(self):
        # The pinned blob is the template of v2.0.0. If this file changes in main the pin must be reviewed again: the Pages job
        # takes the blob from the RELEASE TAG, so this check only guards against a silent edit of the reviewed texts here.
        data = (ROOT / "web/index_pkg.html").read_bytes()
        blob = hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest()           # git blob id without needing a repository
        self.assertEqual(blob, BLOB, "web/index_pkg.html changed: review web/installer_texts.py for the next release")

    def test_texts_are_corrected_and_nothing_old_is_left(self):
        receipt = installer_texts.apply(self.site, "2.0.0", BLOB)
        text = self.page.read_text(encoding="utf-8")
        self.assertNotIn("1.0.0", re.sub(r"CC0 1\.0|OFL 1\.1|SIL OFL 1\.1", "", text))
        self.assertNotIn("Caravel 1.x cannot open", text)
        self.assertNotIn("Caravel 1.x は", text)
        self.assertIn("Continue to install Caravel 2.0.0.", text)
        self.assertIn("not data saved by an older 0.x release", text)
        self.assertIn("AFTERBURNER = OFF", text)
        self.assertIn("Return from 1.x / 2.x to Classic 0.13.0", text)
        self.assertEqual(receipt["version"], "2.0.0")
        self.assertNotEqual(receipt["installer_sha256"]["before"], receipt["installer_sha256"]["after"])

    def test_the_unchanged_template_is_reviewed_for_2_1(self):
        self.assertEqual(installer_texts.apply(self.site, "2.1.0", BLOB)["version"], "2.1.0")
        self.assertIn("2.1.0", (self.site / installer_texts.PATH).read_text(encoding="utf-8"))

    def test_the_unchanged_template_is_reviewed_for_2_1_1(self):
        self.assertEqual(installer_texts.apply(self.site, "2.1.1", BLOB)["version"], "2.1.1")
        self.assertIn("2.1.1", (self.site / installer_texts.PATH).read_text(encoding="utf-8"))

    def test_the_unchanged_template_is_reviewed_for_2_2_0(self):
        self.assertEqual(installer_texts.apply(self.site, "2.2.0", BLOB)["version"], "2.2.0")
        self.assertIn("2.2.0", (self.site / installer_texts.PATH).read_text(encoding="utf-8"))

    def test_the_unchanged_template_is_reviewed_for_2_3_0(self):
        self.assertEqual(installer_texts.apply(self.site, "2.3.0", BLOB)["version"], "2.3.0")
        self.assertIn("2.3.0", (self.site / installer_texts.PATH).read_text(encoding="utf-8"))

    def test_the_unchanged_template_is_reviewed_for_2_3_1(self):
        self.assertEqual(installer_texts.apply(self.site, "2.3.1", BLOB)["version"], "2.3.1")

    def test_the_guard_wiring_and_the_script_are_untouched(self):
        before = self.page.read_text(encoding="utf-8")
        installer_texts.apply(self.site, "2.0.0", BLOB)
        after = self.page.read_text(encoding="utf-8")
        for line in before.splitlines():
            if re.match(r"\s+brk\w+: ", line) or "1.x" in line:
                continue
            self.assertIn(line, after.splitlines(), line[:80])
        for control in installer_texts.GUARDS:
            self.assertIn(control, after)

    def test_the_rewritten_script_still_parses(self):
        if not shutil.which("node"):
            self.skipTest("node missing")
        installer_texts.apply(self.site, "2.0.0", BLOB)
        script = re.search(r'<script type="module">([\s\S]*)</script>', self.page.read_text(encoding="utf-8"))[1]
        path = self.site / "installer.mjs"
        path.write_text(script, encoding="utf-8")
        result = subprocess.run(["node", "--check", str(path)], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_an_unreviewed_template_or_release_is_refused(self):
        for blob, version in (("0" * 40, "2.0.0"), (BLOB, "2.4.0"), (BLOB, "1.2.2")):
            with self.assertRaisesRegex(ValueError, "not reviewed"):
                installer_texts.apply(self.site, version, blob)
        self.assertEqual(self.page.read_text(encoding="utf-8"), template())

    def test_missing_or_duplicated_text_is_refused_and_the_page_is_not_written(self):
        original = self.page.read_text(encoding="utf-8")
        for broken in (original.replace("brk4:", "brkFour:"),                      # key missing
                       original.replace("Connect the running 1.x device first", "Connect the device first"),
                       original + '\n    brkLead: "extra",\n'):                     # key three times
            self.page.write_text(broken, encoding="utf-8")
            with self.assertRaises(ValueError):
                installer_texts.apply(self.site, "2.0.0", BLOB)
            self.assertEqual(self.page.read_text(encoding="utf-8"), broken)

    def test_a_guardless_or_preview_page_is_refused(self):
        original = self.page.read_text(encoding="utf-8")
        for broken in (original.replace('id="brk-backup"', 'id="gone"'), original + "local preview"):
            self.page.write_text(broken, encoding="utf-8")
            with self.assertRaises(ValueError):
                installer_texts.apply(self.site, "2.0.0", BLOB)
            self.assertEqual(self.page.read_text(encoding="utf-8"), broken)

    def test_no_replacement_can_break_a_js_string(self):
        for key, values in installer_texts.DICTIONARY.items():
            for value in values:
                self.assertNotRegex(value, r'["\\\n]', key)


if __name__ == "__main__":
    unittest.main()
