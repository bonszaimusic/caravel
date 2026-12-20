#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""Add the 2.x guides to an existing verified site (the 2.x counterpart of v1_docs.py).

No firmware/emulator build, deployment or source-tree mutation. Differences to the 1.x page set:
  * the documentation comes from a PINNED commit (--docs-commit) that must descend from the release commit and may differ
    from it only in documentation files (docs/, CHANGELOG.md, RELEASE-NOTES.md, README.md): published pages can be
    corrected without a new release, and unreleased work of main never leaks onto the site;
  * guides, release notes (docs/release-2.5.0.md) and docs/screens-and-sets.md; the 1.0 audio diagrams are NOT published
    (they show the 1.x FX routing with AFTERBURNER);
  * no Academy: the lessons were written for the 1.x screens and live in the /v1/ archive;
  * the user manual (/manual/) replaced the guides: web/guide_redirects.py says per page whether it redirects to a manual
    chapter or stays with an "Outdated, see the manual" banner, and the guides index redirects to the manual.
Only the landing page changes besides the added files.
"""
import argparse
import html
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import guide_redirects
import v1_docs
from v1_docs import GUIDES, PIN, STYLE, digest, read_source, relative, render, source_path, title, tree

PAGES = {**{f"docs/tutorials/{name}.md": f"tutorials/{name}/index.html" for name in GUIDES},
         "docs/release-2.5.0.md": "tutorials/release-notes/index.html",
         "docs/screens-and-sets.md": "tutorials/screens-and-sets/index.html",
         "docs/engines/overview.md": "tutorials/engines/index.html",
         "docs/engines/tips.md": "tutorials/engine-tips/index.html"}
DOC_FILES = re.compile(r"(?:docs/.*|CHANGELOG\.md|RELEASE-NOTES\.md|README\.md)")
VERSION = re.compile(r"[2-9]\.[0-9]+\.[0-9]+")
EDITOR_OLD = v1_docs.OLD_EDITOR_BLURB
# The user manual sits at /manual/ (web/manual_site.py, built by web/pages_site.sh after this step): every remaining guide page
# links it first and highlighted. web/manual_links.py checks that these links resolve, web/guide_redirects.py the redirects.
MANUAL_PILL = "background:#ffbd58;color:#1a1205;border-radius:99px;padding:3px 10px;font-weight:700;text-decoration:none"


def git(repo, *args):
    return subprocess.check_output(["git", "-C", str(repo), *args], text=True)


def check_pin(repo, release_commit, docs_commit):
    """The docs commit descends from the release commit and adds nothing but documentation."""
    if not PIN.fullmatch(release_commit) or not PIN.fullmatch(docs_commit):
        raise ValueError("full release and documentation commits required")
    if subprocess.run(["git", "-C", str(repo), "merge-base", "--is-ancestor", release_commit, docs_commit]).returncode:
        raise ValueError("documentation commit does not descend from the release commit")
    other = [name for name in git(repo, "diff", "--name-only", release_commit, docs_commit).split("\n")
             if name and not DOC_FILES.fullmatch(name)]
    if other:
        raise ValueError("documentation commit changes non-documentation files: " + ", ".join(other[:5]))


def page_shell(label, body, output, docs_commit, version, notice=""):
    esc = html.escape
    nav = [("Installer", "webapp/installer/index.html"),
           ("Editor", "webapp/editor/index.html"), ("Emulator", "emulator/index.html"), ("All versions", "versions/index.html")]
    links = (f'<a href="{relative(output, "manual/index.html")}" style="{MANUAL_PILL}">MANUAL</a> '
             + " ".join(f'<a href="{relative(output, target)}">{text}</a>' for text, target in nav))
    return (f'<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">'
            f'<title>{esc(label)} — Caravel {esc(version)}</title><style>{STYLE}</style></head><body><nav>{links}</nav>{notice}'
            f'<aside class="status"><strong>Caravel {esc(version)}</strong><br>Release documentation. '
            'FORMAT 2 is unchanged: projects of 1.x open in 2.x; AFTERBURNER values are ignored and saved as OFF. '
            'A project that uses NOISE or ELASTIC SYNC does not open on 2.1.'
            f'<br>The Academy lessons and their videos show Caravel 1.x (old controls) and stay frozen in the <a href="{relative(output, "v1/emulator/index.html")}#stage-1">1.x archive</a>; a 2.x Academy follows.</aside>'
            f'<main><h1>{esc(label)}</h1>{body}</main><footer>Documentation source <code>{docs_commit}</code>. '
            f'<a href="{relative(output, "tutorials/SOURCE.json")}">Source and byte-preservation receipt</a> · '
            f'<a href="{relative(output, f"firmware/caravel-{version}-source.tar.gz")}">Matching source archive</a></footer></body></html>\n')


def landing(text, version):
    if text.count("<main>") != 1 or text.count(EDITOR_OLD) != 1:
        raise ValueError("landing markers changed")
    notice = (f'<section class="box" id="v2-release-status"><span class="tag">CARAVEL {html.escape(version)}</span>'
              '<h2>Two new PHYS models, BBD and B.LOOP, and a colour for each PHYS model</h2>'
              '<p><a href="tutorials/release-notes/">Release notes and compatibility</a> · '
              f'<a href="{guide_redirects.target("tutorials/screens-and-sets/index.html", "index.html")}">Screens and sets</a> · '
              f'<a href="{guide_redirects.target("tutorials/index.html", "index.html")}">MANUAL — every page and every knob</a></p>'
              '<p>FORMAT 2 is unchanged. Projects of 2.3, 2.2, 2.1 and 1.x open here (the AFTERBURNER values of a 1.x project are ignored '
              'and saving writes AFTERBURNER = OFF). A project that uses NOISE or ELASTIC SYNC does not open on 2.1, so keep a '
              'backup before you upgrade.</p>'
              '<p>The <strong>Caravel 1.x Academy</strong> (old controls) stays frozen in the '
              '<a href="v1/emulator/#stage-1">1.x archive emulator</a>; its videos show 1.x too. A 2.x Academy follows.</p></section>')
    return text.replace("<main>", "<main>\n" + notice, 1).replace(EDITOR_OLD, v1_docs.NEW_EDITOR_BLURB)


def build(site, source, release_commit, docs_commit, out):
    if Path(site).is_symlink() or Path(source).is_symlink():
        raise ValueError("linked site/source root refused")
    site, source, out = Path(site).resolve(), Path(source).resolve(), Path(out).absolute()
    check_pin(source, release_commit, docs_commit)
    if out.exists() or out.is_symlink():
        raise ValueError("output exists; refuse overwrite")
    out = out.resolve()
    if any(out == root or out.is_relative_to(root) or root.is_relative_to(out) for root in (site, source)):
        raise ValueError("output overlaps input")
    before = tree(site)
    record = json.loads((site / "firmware/release-build.json").read_text())
    if record.get("source", {}).get("commits", {}).get(".") != release_commit or not VERSION.fullmatch(str(record.get("version"))):
        raise ValueError("site/release commit or version mismatch")
    version = record["version"]
    unmapped = sorted({*PAGES.values(), "tutorials/index.html"} ^ set(guide_redirects.REDIRECTS))
    if unmapped:
        raise ValueError("guide pages and the redirect table differ: " + ", ".join(unmapped))
    if (site / "tutorials").exists():
        raise ValueError("refuse to replace existing tutorials")
    sources, assets = {}, {}
    for name in PAGES:
        sources[name] = read_source(source, docs_commit, name)
    for name, (data, _) in list(sources.items()):
        for url in re.findall(r"!\[[^\]]*\]\(([^)\s]+)\)", data.decode()):
            path = source_path(name, url)
            if not re.fullmatch(r"docs/tutorials/img/one-[a-z-]+\.png", path):
                raise ValueError("unselected image referenced: " + path)
            assets[path] = "tutorials/assets/" + path.removeprefix("docs/tutorials/")
    for name in assets:
        sources[name] = read_source(source, docs_commit, name)
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".v2-docs-", dir=out.parent) as temporary:
        stage = Path(temporary) / "site"
        shutil.copytree(site, stage)
        (stage / "index.html").write_text(landing((site / "index.html").read_text(encoding="utf-8"), version), encoding="utf-8")
        receipt = {"schema": 1, "kind": "published-2.x-documentation", "version": version, "release_commit": release_commit,
                   "docs_commit": docs_commit, "not_a_deployment": True, "sources": {}, "original_site_sha256": before}
        for name, (data, blob) in sorted(sources.items()):
            target = assets.get(name) or "tutorials/source/" + name
            path = stage / target
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
            receipt["sources"][name] = {"git_blob": blob, "sha256": digest(data), "bytes": len(data), "copy": target}
        for name, output in PAGES.items():
            text = sources[name][0].decode("utf-8")
            path = stage / output
            path.parent.mkdir(parents=True, exist_ok=True)
            if guide_redirects.REDIRECTS[output] is None:
                page = page_shell(title(text), render(text, name, output, assets), output, docs_commit, version,
                                  "" if output in guide_redirects.CURRENT else guide_redirects.banner(output))
            else:
                page = guide_redirects.redirect_page(output, title(text), STYLE)
            path.write_text(page, encoding="utf-8")
        (stage / "tutorials/index.html").write_text(
            guide_redirects.redirect_page("tutorials/index.html", f"Caravel {version} guides", STYLE), encoding="utf-8")
        after = tree(stage)
        if any(after.get(name) != value for name, value in before.items() if name != "index.html"):
            raise ValueError("an existing site file changed")
        receipt["original_site_files_unchanged"] = len(before) - 1
        receipt["added_files_sha256"] = {name: value for name, value in after.items() if name not in before}
        (stage / "tutorials/SOURCE.json").write_text(json.dumps(receipt, indent=2, sort_keys=True) + "\n")
        stage.rename(out)
    if tree(site) != before:
        raise ValueError("input site changed during assembly")
    return receipt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("site", "source", "out"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--release-commit", required=True, help="the commit of the release tag (the site's release-build.json names it)")
    parser.add_argument("--docs-commit", required=True, help="pinned documentation commit (descends from the release commit)")
    args = parser.parse_args()
    try:
        receipt = build(args.site, args.source, args.release_commit, args.docs_commit, args.out)
    except (ValueError, OSError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"2.x documentation assembly refused: {error}\n")
    print(json.dumps({"docs_commit": receipt["docs_commit"], "original_site_files_unchanged": receipt["original_site_files_unchanged"],
                      "source_files": len(receipt["sources"]), "added_files": len(receipt["added_files_sha256"]) + 1}, sort_keys=True))


if __name__ == "__main__":
    main()
