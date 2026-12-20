#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""Make the published 2.x installer page from the page of the release tag: its texts, no Classic return, no checkboxes.

The installer template of a release tag is fixed: web/index_pkg.html carries texts written for 1.0.0, a way back to 0.13
(Classic) and two checkboxes that had to be ticked before Install. The Pages job changes exactly this in the assembled site:

  * the texts of DICTIONARY speak of the release ({V});
  * the "Classic 0.13 return" box and its script are cut (owner 2026-12-19: no Classic on the site);
  * the two checkboxes are cut (owner 2026-12-19). What protects the data stays: on a running Caravel the installer saves a
    complete backup file first and asks once more before it writes.

The template blob must be one reviewed here (APPROVED), every piece must be found the expected number of times, and the result
must still contain the backup and the question; otherwise the job fails. The embedded libraries and the package metadata are
not touched. The original and the result are recorded in a receipt outside the site.

  python3 web/installer_texts.py --site SITE --version 2.0.0 --template-blob <git blob of web/index_pkg.html> --receipt FILE
"""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

PATH = "webapp/installer/index.html"
APPROVED = {
    # git blob of web/index_pkg.html in v2.0.0, v2.1.0, v2.1.1, v2.2.0, v2.3.0, v2.3.1, v2.3.2 and v2.5.0 (the reviewed template, unchanged) -> the releases reviewed with it
    "486ed3c01d78a3e11b62010dd39ae4d8f616eaef": ("2.0.0", "2.1.0", "2.1.1", "2.2.0", "2.3.0", "2.3.1", "2.3.2", "2.5.0"),
}

# key -> (Japanese, English); {V} is the release version. No quotes or backslashes: the values live in JS string literals.
DICTIONARY = {
    "brkTag": ("インストールの前に", "Before you install"),
    "brkLead": (
        "FM-1 で Caravel が動いている場合、インストーラーはまず全体バックアップをファイルに保存します。このファイルは残しておいてください。",
        "If your FM-1 runs Caravel, the installer first saves a complete backup as a file. Keep that file."),
    "brk1": (
        "1.x と 2.x のプロジェクトは {V} で開けます（1.x の AFTERBURNER は除く）。0.x のデータは開けません。",
        "Projects of 1.x and 2.x open in {V}, those of 1.x without their AFTERBURNER. Data of 0.x versions does not open."),
    "brk4": (
        "元に戻すには、以前のファームウェアをもう一度インストールし、そのバックアップを読み込みます。",
        "To go back, install the old firmware again and load its backup."),
    "brkConfirm": (
        "全体バックアップファイルはパソコンに保存できましたか？ 続けると Caravel {V} を書き込みます。",
        "Is the complete backup file saved on this computer? Continue to install Caravel {V}."),
}
# Texts of the cut parts: both languages of each key go.
DROPPED = ("brk2", "brk3", "brkUnderstand", "brkBackup")
GUARDS = ('id="breaking"', "await captureBackup(", 'confirm(t("brkConfirm"))', 'confirm(t("brkNoAutoConfirm"))',
          'confirm(t("brkLoaderConfirm"))')


def fail(message):
    raise ValueError(message)


def rewrite(text, version):
    for key, (ja, en) in DICTIONARY.items():
        for value in (ja, en):
            if re.search(r'["\\]', value):
                fail("replacement for %s contains a quote or backslash" % key)
        pattern = re.compile(r'(?m)^(\s+%s: )"(.*)",$' % re.escape(key))
        found = pattern.findall(text)
        if len(found) != 2:
            fail("installer text %s expected twice (ja, en), found %d" % (key, len(found)))
        values = iter((ja, en))
        text = pattern.sub(lambda m: m[1] + '"' + next(values).replace("{V}", version) + '",', text)
    for key in DROPPED:
        text, count = re.subn(r'(?m)^\s+%s: ".*",\n' % re.escape(key), "", text)
        if count != 2:
            fail("installer text %s expected twice (ja, en), found %d" % (key, count))
    return remove_checkboxes(remove_classic_return(text))


def _cut(text, what, start, end, keep_end=False):
    """Cut from start to end. Both must be found, start exactly once."""
    if text.count(start) != 1:
        fail("%s: expected once, found %d" % (what, text.count(start)))
    begin = text.index(start)
    stop = text.find(end, begin + len(start))
    if stop < 0:
        fail("%s: no end" % what)
    return text[:begin] + text[stop if keep_end else stop + len(end):]


def _replace(text, old, new):
    if text.count(old) != 1:
        fail("installer part expected once, found %d: %s" % (text.count(old), old))
    return text.replace(old, new)


def remove_classic_return(text):
    """Cut the way back to 0.13 (box and script); also used for the installer of the 1.x archive."""
    if 'id="classic-go"' not in text and '$("classic-' not in text:
        return text
    text = _cut(text, "Classic box", '    <section class="box sec" lang="en">\n      <span class="tag">Classic 0.13 return</span>', "    </section>\n")
    text = _cut(text, "Classic state", "let classicBackup = null, classicImage = null;\nconst classicReady = ", ";\n")
    # The installer of the 1.x archive (W2 recovery) locks with "busy" and has the UBOOT button on the same line.
    for what, pattern in (("go", r'  \$\("classic-go"\)\.disabled = (?:on|busy) \|\| !classicReady\(\);[ \n]'),
                          ("fields", r'  for \(const id of \["classic-backup","classic-package","classic-confirm"\]\) \$\(id\)\.disabled = (?:on|busy);\n')):
        text, count = re.subn(pattern, "", text)
        if count != 1:
            fail("Classic lock (%s): expected once, found %d" % (what, count))
    text = _cut(text, "Classic script", '$("classic-confirm").addEventListener("input"', '$("stock-go").addEventListener("click"', keep_end=True)
    if re.search(r'classic-(?:go|backup|package|confirm)|classicReady|classicImage|Caravel-Classic-restore', text):
        fail("a part of the Classic return is left in the installer")
    return text


def remove_checkboxes(text):
    """Cut the two acknowledgements: Install is ready as soon as the package is verified. Backup and question stay."""
    for key in ("brk-understand", "brk-backup"):
        text = _cut(text, key, '      <p class="small"><label><input type="checkbox" id="%s">' % key, "</p>\n")
    for key in ("brk2", "brk3"):
        text = _replace(text, '        <li data-t="%s"></li>\n' % key, "")
    text = _cut(text, "brkReady", "const brkReady = ", "\n")
    text = _replace(text, '$("go").disabled = on || !image || !brkReady();', '$("go").disabled = on || !image;')
    text = _replace(text, "if (writing || !image || !brkReady()) return;", "if (writing || !image) return;")
    text = _replace(text, '  for (const id of ["brk-understand", "brk-backup"]) $(id).disabled = on; };\n', "};\n")
    text = _cut(text, "checkbox listener", 'for (const id of ["brk-understand", "brk-backup"]) $(id).addEventListener(', "\n")
    if re.search(r"brk-understand|brk-backup|brkReady|brkUnderstand|brkBackup", text):
        fail("a part of the checkboxes is left in the installer")
    return text


def apply(site, version, template_blob):
    if version not in APPROVED.get(template_blob, ()):
        fail("installer template %s is not reviewed for release %s: review the texts of web/installer_texts.py first"
             % (template_blob, version))
    page = Path(site) / PATH
    if page.is_symlink() or not page.is_file():
        fail("installer page missing")
    original = page.read_text(encoding="utf-8")
    result = rewrite(original, version)
    if any(control not in result for control in GUARDS) or "local preview" in result:
        fail("rewritten installer lost the guard or carries a preview label")
    if result == original:
        fail("installer texts did not change")
    page.write_text(result, encoding="utf-8")
    return {"schema": 1, "kind": "installer-texts", "version": version, "template_blob": template_blob,
            "installer_sha256": {"before": hashlib.sha256(original.encode()).hexdigest(),
                                 "after": hashlib.sha256(result.encode()).hexdigest()},
            "keys": sorted(DICTIONARY), "dropped": sorted(DROPPED),
            "removed": ["classic-return", "checkboxes"]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--site", required=True)
    parser.add_argument("--version", required=True)
    parser.add_argument("--template-blob", required=True)
    parser.add_argument("--receipt", required=True)
    args = parser.parse_args()
    receipt = Path(args.receipt)
    try:
        if receipt.exists():
            fail("receipt exists")
        data = apply(args.site, args.version, args.template_blob)
    except (ValueError, OSError) as error:
        sys.exit("installer texts refused: " + str(error))
    receipt.write_text(json.dumps(data, indent=2, sort_keys=True) + "\n")
    print("installer page of release %s: %d texts, no Classic return, no checkboxes" % (args.version, len(DICTIONARY)))


if __name__ == "__main__":
    main()
