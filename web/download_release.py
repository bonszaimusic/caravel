#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""Download the complete flat inventory of one published release (the files of its SHA256SUMS) with the gh CLI.

  python3 web/download_release.py TAG REPO DIR [--extra NAME]

Extra standalone ZIPs (Caravel-0.13.0-frozen-site.zip) are separate release assets, not members of the strict firmware
SHA256SUMS inventory: --extra downloads such an asset next to DIR (DIR + "-extra"), never into it. The manifest is checked
line by line before anything else is downloaded. A pure function (inventory) holds the parsing so it can be tested offline.
"""
import argparse
import re
import subprocess
from pathlib import Path


def inventory(sums: bytes) -> list:
    names = []
    for line in sums.splitlines(keepends=True):
        match = re.fullmatch(rb"[0-9a-f]{64}  ([A-Za-z0-9][A-Za-z0-9._-]*)\n", line)
        if not match:
            raise ValueError("Invalid or unsafe release manifest entry")
        name = match[1].decode("ascii")
        if name == "SHA256SUMS" or name in names:
            raise ValueError("Duplicate or self-referencing release manifest entry")
        names.append(name)
    if not names:
        raise ValueError("Empty release manifest")
    return names


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tag")
    parser.add_argument("repo")
    parser.add_argument("directory", type=Path)
    parser.add_argument("--extra", action="append", default=[])
    args = parser.parse_args()
    root = args.directory
    root.mkdir(parents=True)
    command = ["gh", "release", "download", args.tag, "--repo", args.repo, "--dir", str(root)]
    subprocess.run(command + ["--pattern", "SHA256SUMS"], check=True)
    try:
        names = inventory((root / "SHA256SUMS").read_bytes())
    except ValueError as error:
        raise SystemExit(str(error))
    subprocess.run(command + [arg for name in names for arg in ("--pattern", name)], check=True)
    for name in args.extra:
        extra = root.with_name(root.name + "-extra")
        extra.mkdir(exist_ok=True)
        subprocess.run(["gh", "release", "download", args.tag, "--repo", args.repo, "--dir", str(extra), "--pattern", name], check=True)


if __name__ == "__main__":
    main()
