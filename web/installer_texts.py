#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""Correct the release-specific texts of the 2.x installer page (the tag's page still speaks of Caravel 1.x and 1.0.0).

The installer template of a release tag is fixed: web/index_pkg.html of v2.0.0 carries the texts written for 1.0.0 ("will not
load in 1.0.0", "Continue to install Caravel 1.0.0", "Caravel 1.x cannot open ..."). The Pages job rewrites ONLY those texts in the
assembled site, never the guard wiring, the embedded libraries or the package metadata:

  * the template blob must be one reviewed here (APPROVED); a later release needs a new review, so an unseen template is refused;
  * every key / phrase must be found the expected number of times, and the replaced page must still contain the guard controls;
  * nothing else in the site changes (checked), the original and the result are recorded in a receipt outside the site.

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
    # git blob of web/index_pkg.html in v2.0.0, v2.1.0, v2.1.1, v2.2.0, v2.3.0 and v2.3.1 (the reviewed template, unchanged) -> the releases reviewed with it
    "486ed3c01d78a3e11b62010dd39ae4d8f616eaef": ("2.0.0", "2.1.0", "2.1.1", "2.2.0", "2.3.0", "2.3.1"),
}

# key -> (Japanese, English); {V} is the release version. No quotes or backslashes: the values live in JS string literals.
DICTIONARY = {
    "brkLead": (
        "FORMAT 2: Caravel 2.x は 1.x で保存したプロジェクトを開けますが、旧 0.x リリースで保存したデータは開けません。",
        "FORMAT 2: Caravel 2.x opens projects saved by 1.x, but not data saved by an older 0.x release."),
    "brk1": (
        "0.x のプロジェクト、ユーザー音色、お気に入り、設定、バックアップは {V} では読み込めません。FM-1 のメモリには残りますが（消去するか上書き保存するまで）、読めるのは旧ファームウェアだけです。1.x のデータは読み込めますが、AFTERBURNER は別です。{V} には AFTERBURNER がないため、その値は無視され、プロジェクトを保存すると AFTERBURNER = OFF になります。",
        "Projects, user sounds, favourites, settings and backups of 0.x firmware will not load in {V}. They stay untouched in the FM-1's memory until you erase or save over them, but only the old firmware can read them. Data of 1.x loads, except AFTERBURNER: {V} has no AFTERBURNER, so its values are ignored and saving a project writes AFTERBURNER = OFF."),
    "brk3": (
        "操作と画面を組み替えました（新しい PLAY / BUILD ページ、PLAY セット、トラックごとの相対 WET/DRY）。先にリリースノートを読んでください。",
        "The screens and controls were rearranged (new PLAY and BUILD pages, PLAY sets, relative WET/DRY per track). Read the release notes first."),
    "brk4": (
        "1.x に戻すには 1.x ファームウェアをもう一度インストールし、アップグレード前に保存したバックアップを読み込みます。{V} で保存したプロジェクトは AFTERBURNER = OFF になります。Classic に戻すには Classic をインストールし直し、Classic のバックアップを復元します。Classic は 1.x や 2.x で作ったデータを読めません。",
        "Going back to 1.x means reinstalling the 1.x firmware and restoring the backup saved before upgrading; a project saved with {V} stores AFTERBURNER = OFF. Going back to Classic means reinstalling Classic and restoring the Classic backup saved before upgrading. Firmware reinstall alone does not restore old data. Classic cannot read anything made in 1.x or 2.x."),
    "brkUnderstand": (
        "0.x リリースのデータが {V} で読み込めなくなること、1.x プロジェクトの AFTERBURNER が保持されないことを理解しました。",
        "I understand that data of 0.x releases will not load in {V}, and that AFTERBURNER of 1.x projects is not kept."),
    "brkConfirm": (
        "全体バックアップファイルはパソコンに保存できましたか？ 続けると Caravel {V} を書き込みます。0.x のプロジェクトと音色は {V} では開けません。1.x プロジェクトの AFTERBURNER は保持されません。",
        "Has the complete backup file been saved to this computer? Continue to install Caravel {V}. Projects and sounds of 0.x releases will not open in it; AFTERBURNER of 1.x projects is not kept."),
}
# Other English-only phrases of the page: (old, new, expected count).
PHRASES = (
    ("Return from 1.x to Classic 0.13.0", "Return from 1.x / 2.x to Classic 0.13.0", 1),
    ("Back up 1.x and return to Classic", "Back up 1.x / 2.x and return to Classic", 1),
    ("Your 1.x backup can only be restored after reinstalling 1.x. The return requires a running 1.x device;",
     "Your 1.x / 2.x backup can only be restored after reinstalling that release. The return requires a running 1.x or 2.x device;", 1),
    ("Connect the running 1.x device first", "Connect the running 1.x / 2.x device first", 1),
    ("This return is only for a running 1.x device", "This return is only for a running 1.x / 2.x device", 1),
    ("the new 1.x backup and Caravel-Classic-restore JSON", "the new 1.x / 2.x backup and Caravel-Classic-restore JSON", 1),
)
GUARDS = ('id="breaking"', 'id="brk-understand"', 'id="brk-backup"', "const brkReady = ")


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
    for old, new, count in PHRASES:
        if text.count(old) != count:
            fail("installer phrase not found %d time(s): %r" % (count, old))
        text = text.replace(old, new)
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
            "keys": sorted(DICTIONARY), "phrases": len(PHRASES)}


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
    print("installer texts of release %s corrected (%d keys, %d phrases)" % (args.version, len(DICTIONARY), len(PHRASES)))


if __name__ == "__main__":
    main()
