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
        self.assertIn("Data of 0.x versions does not open.", text)
        self.assertIn("without their AFTERBURNER", text)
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

    def test_the_unchanged_template_is_reviewed_for_2_3_2(self):
        self.assertEqual(installer_texts.apply(self.site, "2.3.2", BLOB)["version"], "2.3.2")

    def test_the_unchanged_template_is_reviewed_for_2_5_0(self):
        self.assertEqual(installer_texts.apply(self.site, "2.5.0", BLOB)["version"], "2.5.0")

    def test_only_the_reviewed_parts_change(self):
        # Apart from the Classic box and script (checked below) only lines of the notice and of its checkboxes may change.
        before = installer_texts.remove_classic_return(self.page.read_text(encoding="utf-8")).splitlines()
        installer_texts.apply(self.site, "2.0.0", BLOB)
        after = self.page.read_text(encoding="utf-8").splitlines()
        for line in before:
            if line not in after:
                self.assertRegex(line, r"brk|lockInstaller = ", line[:90])
        for control in installer_texts.GUARDS:
            self.assertIn(control, "\n".join(after))
        added = [line for line in after if line not in before]
        self.assertEqual(len(added), 2 * len(installer_texts.DICTIONARY) + 2, added)   # the texts and the two wirings

    def test_the_classic_return_and_the_checkboxes_are_gone(self):
        installer_texts.apply(self.site, "2.0.0", BLOB)
        text = self.page.read_text(encoding="utf-8")
        self.assertNotRegex(text, "(?i)classic")
        self.assertNotIn('type="checkbox" id="brk', text)
        self.assertIn('id="stock-go"', text)                                  # the way back to the official V15 stays
        self.assertIn('id="stock-recovery"', text)

    def test_the_archive_page_loses_only_the_classic_return(self):
        text = installer_texts.remove_classic_return(template())
        self.assertNotIn("classic-go", text)
        self.assertIn("const brkReady = ", text)
        self.assertEqual(installer_texts.remove_classic_return(text), text)   # already without it
        with self.assertRaises(ValueError):
            installer_texts.remove_classic_return(template().replace('<span class="tag">Classic 0.13 return</span>', ""))

    def test_the_1x_recovery_installer_loses_the_classic_return_and_still_parses(self):
        page = (ROOT / "web/hotfix_w2/index_pkg.html").read_text(encoding="utf-8")
        text = installer_texts.remove_classic_return(page)
        self.assertNotRegex(text, r"classic-|classicReady|Classic 0\.13")
        for kept in ('$("uboot-go").disabled = busy;', "const brkReady = ", '$("stock-go").addEventListener("click"'):
            self.assertEqual(text.count(kept), page.count(kept), kept)
            self.assertIn(kept, text)
        if shutil.which("node"):
            script = re.search(r'<script type="module">([\s\S]*)</script>', text)[1].replace("/*META*/", "{}")
            path = self.site / "w2.mjs"
            path.write_text(script, encoding="utf-8")
            result = subprocess.run(["node", "--check", str(path)], capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)

    def test_the_simple_page_behaves_like_the_guarded_one(self):
        if not shutil.which("node"):
            self.skipTest("node missing")
        path = self.site / "simple.html"
        path.write_text(installer_texts.rewrite((ROOT / "web/index_pkg.html").read_text(encoding="utf-8"), "2.0.0"), encoding="utf-8")
        result = subprocess.run(["node", str(ROOT / "web/test_breaking_behavior.mjs"), str(path)], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr[-1500:])
        self.assertIn("backup and download before write ok", result.stdout)
        self.assertIn("backup exception fails closed ok", result.stdout)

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
                       original.replace("const brkReady = ", "const ready = "),            # wiring changed
                       original.replace("Classic 0.13 return", "Old return"),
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
