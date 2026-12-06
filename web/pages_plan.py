#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""Decide what the Pages job builds: the release version (2.x only) and the pins of the 1.x archive and the guides.

  python3 web/pages_plan.py --pins web/pages_pins.json [--version X.Y.Z | --tag vX.Y.Z]   (writes GITHUB_ENV / GITHUB_OUTPUT)

Rules: the default site is the CURRENT line. A 2.x release is built with its own tag; 1.x only exists as the /v1/ archive,
rebuilt from the pinned legacy tag, and 0.x is the frozen Classic archive. Anything else is refused, so a retriggered old
workflow can never put an old release at the default URLs. No network except `gh release view` for the selected tag.
"""
import argparse
import json
import os
import re
import subprocess
import sys

VERSION = re.compile(r"[0-9]\.[0-9]{1,2}(?:\.[0-9]){0,2}(?:-[A-Za-z0-9]+(?:-[A-Za-z0-9]+)*)?")
FULL = re.compile(r"[2-9]\.[0-9]{1,2}\.[0-9]")
COMMIT = re.compile(r"[0-9a-f]{40}")


def load_pins(path):
    with open(path, encoding="utf-8") as handle:
        pins = json.load(handle)
    legacy = pins.get("legacy") or {}
    if (pins.get("schema") != 1 or not re.fullmatch(r"1\.[0-9]+\.[0-9]+", str(legacy.get("version")))
            or legacy.get("tag") != "v" + str(legacy.get("version")) or not COMMIT.fullmatch(str(legacy.get("commit")))):
        raise ValueError("invalid legacy pin")
    for version, commit in (pins.get("docs") or {}).items():
        if not FULL.fullmatch(version) or not COMMIT.fullmatch(str(commit)):
            raise ValueError("invalid documentation pin for " + str(version))
    return pins


def plan(version, pins):
    if not version or not VERSION.fullmatch(version):
        raise ValueError("Invalid release version")
    if not FULL.fullmatch(version):
        raise ValueError("Refusing release %s: the default site is the current 2.x line (1.x is rebuilt as the /v1/ archive from "
                         "its pinned tag, Classic is bundled from the frozen archive)" % version)
    legacy = pins["legacy"]
    return {"VER": version, "RELEASE_TAG": "v" + version, "EMU_VERSION": "v" + version.lower(),
            "DOCS_COMMIT": (pins.get("docs") or {}).get(version, ""),
            "LEGACY_VER": legacy["version"], "LEGACY_TAG": legacy["tag"], "LEGACY_COMMIT": legacy["commit"]}


def verify_release(tag, repo):
    result = subprocess.run(["gh", "release", "view", tag, "--repo", repo, "--json", "tagName,isDraft,isPrerelease,publishedAt"],
                            check=True, capture_output=True, text=True)
    meta = json.loads(result.stdout)
    if (meta.get("tagName") != tag or meta.get("isDraft") is not False or meta.get("isPrerelease") is not False
            or not meta.get("publishedAt")):
        raise ValueError("Selected release must match the exact tag and be published, non-draft and non-prerelease")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pins", required=True)
    parser.add_argument("--version", default=os.environ.get("INPUT_VERSION", ""))
    parser.add_argument("--tag", default=os.environ.get("TAG", ""))
    parser.add_argument("--repo", default=os.environ.get("GH_REPO", ""))
    parser.add_argument("--offline", action="store_true", help="skip the gh release check (tests, local runs)")
    args = parser.parse_args()
    try:
        pins = load_pins(args.pins)
        version = args.version or args.tag.removeprefix("v")
        if not version and not args.offline:
            version = subprocess.run(["gh", "release", "view", "--repo", args.repo, "--json", "tagName", "--jq", ".tagName"],
                                     check=True, capture_output=True, text=True).stdout.strip().removeprefix("v")
        chosen = plan(version, pins)
        if not args.offline:
            verify_release(chosen["RELEASE_TAG"], args.repo)
    except (ValueError, OSError, subprocess.CalledProcessError) as error:
        sys.exit(str(error))
    for name, value in chosen.items():
        print(name + "=" + value)
    if os.environ.get("GITHUB_ENV"):
        with open(os.environ["GITHUB_ENV"], "a", encoding="utf-8") as output:
            for name, value in chosen.items():
                print(name + "=" + value, file=output)
    if os.environ.get("GITHUB_OUTPUT"):
        with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as output:
            print("tag=" + chosen["RELEASE_TAG"], file=output)
            print("legacy_tag=" + chosen["LEGACY_TAG"], file=output)


if __name__ == "__main__":
    main()
