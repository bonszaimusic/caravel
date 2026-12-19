#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""Compose two independently verified, complete Caravel sites for GitHub Pages.

This is NOT a release builder: both inputs must be independently release verified. No deployment or GitHub write occurs here.

  python3 web/dual_site.py --v1 site-122 --current site-200 --out site     # 2.x at the root, 1.x archive under /v1/

The 0.x generation (Classic) left the site on 2026-12-19; its known URLs redirect (web/default_routes.py, RETIRED).
"""
import argparse
import hashlib
import html
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import default_routes
import installer_texts

SITE_ORIGIN = "https://bonszaimusic.github.io/caravel/"
REQUIRED_PAGES = ("index.html", "webapp/installer/index.html",
                  "webapp/editor/index.html", "emulator/index.html",
                  "tutorials/index.html", "firmware/SHA256SUMS")


def verify_generation_behavior(root: Path) -> dict:
    result = subprocess.run(["node", str(Path(__file__).with_name("check_generation_site.mjs")), str(root)],
                            capture_output=True, text=True, timeout=30)
    if result.returncode:
        raise ValueError("generation behavior check failed: " + result.stderr[-1500:])
    proof = json.loads(result.stdout)
    if proof.get("result") != "PASS":
        raise ValueError("generation behavior not verified")
    return proof


def verify_site(root: Path, version: str) -> dict:
    """Fail closed on unverified/partial/mismatched or linked release sites."""
    if not root.is_dir() or root.is_symlink():
        raise ValueError(f"missing/linked site: {root}")
    for parent, dirs, files in os.walk(root, followlinks=False):
        for item in dirs + files:
            if (Path(parent) / item).is_symlink():
                raise ValueError(f"symlink forbidden in site: {Path(parent) / item}")
    for name in REQUIRED_PAGES:
        if not (root / name).is_file():
            raise ValueError(f"missing site artifact: {name}")
    if not re.fullmatch(r"[1-9]\.[0-9]+\.[0-9]+", version):
        raise ValueError(f"unsupported release generation: {version}")
    landing = (root / "index.html").read_text(encoding="utf-8")
    installer = (root / "webapp/installer/index.html").read_text(encoding="utf-8")
    emulator = (root / "emulator/index.html").read_text(encoding="utf-8")
    if f'<span class="pill">v{version}</span>' not in landing:
        raise ValueError("site landing/version mismatch")
    if f'<small class="version">v{version}</small>' not in emulator:
        raise ValueError("emulator/version mismatch")
    if '"release_verified": true' not in installer or "local preview" in installer:
        raise ValueError("unverified/preview installer refused")
    # The embedded installer preflight must be tied to the package physically
    # staged in this site. Do not infer trust from a version label alone.
    package = root / "firmware" / f"caravel-{version}.fwsc"
    if not package.is_file():
        raise ValueError(f"missing firmware: {package.name}")
    payload = package.read_bytes()
    digest = hashlib.sha256(payload).hexdigest()
    if (f'"version": "{version}"' not in installer or
            f'"pkg": "../../firmware/{package.name}"' not in installer or
            f'"sha256": "{digest}"' not in installer or
            f'"size": {len(payload)}' not in installer):
        raise ValueError("installer package preflight metadata mismatch")
    manifest = (root / "firmware/SHA256SUMS").read_text(encoding="ascii")
    if f"{digest}  {package.name}\n" not in manifest:
        raise ValueError("package digest does not match SHA256SUMS")
    if not (root / "emulator/felucca.wasm").read_bytes().startswith(b"\0asm\x01\0\0\0"):
        raise ValueError("invalid emulator WASM")
    # Every release from 1.0 on (FORMAT 2) carries the breaking-update guard: the backup before the write and a question. Verify
    # the actual wiring, not incidental localized prose. Runtime simulated-MIDI behavior: web/test_breaking_behavior.mjs.
    if not re.search(r'"breaking"\s*:\s*true\b', installer):
        raise ValueError("installer missing breaking=true metadata")
    if 'id="breaking"' not in installer:
        raise ValueError("installer missing the notice before an update")
    guards = [
        r'const\s+breaking\s*=\s*!!meta\.breaking',
        r'if\s*\(breaking\)[^{]*\{.*?captureBackup\(.*?confirm\(t\("brkConfirm"\)\).*?await up\.install\(image,\s*meta\.product,\s*step(?:\s*,\s*\{[^}]*\})?\s*\)',
    ]
    if "brk-understand" in installer or "brk-backup" in installer or "brkReady" in installer:
        # 1.x and the template of the 2.x tags: two acknowledgements, both required.
        if any(control not in installer for control in ('id="brk-understand"', 'id="brk-backup"')):
            raise ValueError("installer missing breaking-update acknowledgement controls")
        guards += [
            r'const\s+brkReady\s*=\s*\(\)\s*=>\s*!breaking\s*\|\|\s*\(\s*\$\("brk-understand"\)\.checked\s*&&\s*\$\("brk-backup"\)\.checked\s*\)',
            r'\$\("go"\)\.disabled\s*=\s*on\s*\|\|\s*!image\s*\|\|\s*!brkReady\(\)',
            r'if\s*\(writing\s*\|\|\s*!image\s*\|\|\s*!brkReady\(\)\)\s*return\s*;',
        ]
    else:
        # The published 2.x page (web/installer_texts.py): no checkboxes, the backup and the question stay.
        guards += [r'\$\("go"\)\.disabled\s*=\s*on\s*\|\|\s*!image\s*;', r'if\s*\(writing\s*\|\|\s*!image\)\s*return\s*;']
    if not all(re.search(expr, installer, re.S) for expr in guards):
        raise ValueError("installer missing functional breaking-update guard")
    verify_generation_behavior(root)
    return {"version": version, "sha256": digest, "bytes": len(payload)}


def rewrite_v1_links(root: Path) -> None:
    """Keep absolute legacy site links inside v1 instead of crossing to the current site."""
    for path in root.rglob("*.html"):
        original = path.read_text(encoding="utf-8")
        updated = re.sub(re.escape(SITE_ORIGIN) + r"(?!v1/|versions/)", SITE_ORIGIN + "v1/", original)
        updated = re.sub(r'(?<=href=")/caravel/(?!v1/|versions/)', '/caravel/v1/', updated)
        if updated != original:
            path.write_text(updated, encoding="utf-8")


def landing_current(newer: dict, older: dict) -> str:
    """The version chooser: the current release and the 1.x archive."""
    return f'''<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Caravel — choose your version</title>
<style>
:root{{color-scheme:dark;font:16px/1.55 system-ui,Arial,sans-serif;background:#110e09;color:#f3e6d0}}
body{{margin:0 auto;max-width:850px;padding:32px 20px 60px}}
header{{border-bottom:1px solid #554129;padding-bottom:18px;margin-bottom:32px}}
h1{{color:#ffaa29;letter-spacing:.15em;margin:0;font-size:2.1rem}}
h2{{font-size:1.15rem}}p{{color:#d1c3ab}}
.grid{{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:20px}}
.card{{display:flex;flex-direction:column;gap:12px;border:1px solid #7c603b;border-radius:12px;
background:#21190f;color:#f3e6d0;padding:22px;text-decoration:none}}
a.card:hover,a.card:focus-visible{{outline:2px solid #ffaa29;outline-offset:2px}}
.card small{{color:#ffaa29;letter-spacing:.1em;font-weight:700}}
.card strong{{font-size:1.5rem}}.card span{{font-size:.93rem;color:#dcc9a8}}
.academy{{margin-top:20px;border-color:#dcff31;background:#1d2410}}.academy small{{color:#dcff31}}.pending{{opacity:.62;border-style:dashed}}.warning{{border-left:3px solid #ffaa29;padding:10px 18px;margin-top:28px}}
a{{color:#ffbd58}}
</style></head><body>
<header><h1>CARAVEL</h1><p>Independent firmware for the M-VAVE FM-1</p></header>
<main><h2>Choose your version</h2><div class="grid">
<a class="card" href="./"><small>CURRENT</small><strong>Caravel {newer["version"]}</strong>
<span>The release to install</span>
<span>Installer · Emulator · Editor · Manual</span></a>
<a class="card" href="v1/"><small>ARCHIVE</small><strong>Caravel {older["version"]}</strong>
<span>The last 1.x version, with the Academy lessons</span>
<span>Installer · Emulator · Editor · Tutorials</span></a></div>
<div class="warning"><strong>Projects of 1.x open in 2.x.</strong>
<p>2.x has no AFTERBURNER: its values in a 1.x project are ignored, and saving with 2.x writes AFTERBURNER = OFF. Keep a backup before you update.
Projects and backups of 0.x versions do not open.</p></div>
<p><a href="https://github.com/bonszaimusic/caravel/releases">GitHub Releases</a> · <a href="https://github.com/bonszaimusic/caravel">Source and documentation</a></p>
</main></body></html>\n'''


def check_no_retired_links(stage: Path) -> None:
    """Nothing on the site may still link to the retired 0.x pages."""
    for path in stage.rglob("*.html"):
        if path.relative_to(stage).parts[0] in ("classic", "0.13"):
            continue
        found = re.search(r'''(?:href|src)\s*=\s*["'](?:https://bonszaimusic\.github\.io)?(?:/caravel/)?(?:classic|0\.13)/''', path.read_text(encoding="utf-8"))
        if found:
            raise ValueError(f"link to the retired 0.x site in {path.relative_to(stage)}: {found[0]}")


def _site_version(site: Path, pattern: str, what: str) -> str:
    installer = (site / "webapp/installer/index.html").read_text(encoding="utf-8")
    match = re.search(r'"version": "(' + pattern + r')"', installer)
    if not match:
        raise ValueError(what)
    return match[1]


def build_current(v1: Path, current: Path, out: Path) -> None:
    """2.x at the default URLs, the verified 1.x site as /v1/."""
    v1, current = (path.resolve(strict=True) for path in (v1, current))
    out = out.absolute()
    if out.exists() or out.is_symlink():
        raise ValueError("output already exists: refuse overwrite")
    out = out.resolve()
    if any(out == src or out.is_relative_to(src) or src.is_relative_to(out) for src in (v1, current)):
        raise ValueError("output cannot contain or overlap input site")
    older = verify_site(v1, _site_version(v1, r"1\.[0-9]+\.[0-9]+", "v1 input must be a published 1.x site"))
    newer = verify_site(current, _site_version(current, r"[2-9]\.[0-9]+\.[0-9]+", "current input must be a published 2.x site"))
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".caravel-dual-", dir=out.parent) as temporary:
        stage = Path(temporary) / "site"
        shutil.copytree(v1, stage / "v1")
        rewrite_v1_links(stage / "v1")
        archived = stage / "v1/webapp/installer/index.html"
        archived.write_text(installer_texts.remove_classic_return(archived.read_text(encoding="utf-8")), encoding="utf-8")
        default_routes.add_archive_note(stage / "v1/index.html", older["version"], newer["version"])
        # The archive keeps working exactly as before; verify it again after the changes above.
        if verify_site(stage / "v1", older["version"]) != older:
            raise ValueError("archived 1.x release identity diverges")
        preserved = default_routes.activate_current(v1, current, stage)
        installed = verify_site(stage, newer["version"])
        if installed != newer:
            raise ValueError("default 2.x release identity diverges")
        (stage / "versions").mkdir()
        (stage / "versions/index.html").write_text(
            default_routes.version_chooser(landing_current(newer, older)), encoding="utf-8")
        versions = {"v1": {"path": "v1/", **older}, "default": {"path": "", **newer}}
        (stage / "versions.json").write_text(json.dumps(versions, indent=2) + "\n", encoding="utf-8")
        check_no_retired_links(stage)
        stage.rename(out)
    print(f"Site verified: default {newer['version']}; v1 archive {older['version']}; old root URLs {preserved}; {out}")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--v1", type=Path, required=True, help="verified 1.x site: becomes the /v1/ archive")
    parser.add_argument("--current", type=Path, required=True, help="verified 2.x site: the default at the root")
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    try:
        build_current(args.v1, args.current, args.out)
    except (ValueError, OSError, UnicodeError) as error:
        parser.exit(1, f"dual-site verification failed: {error}\n")


if __name__ == "__main__":
    main()
