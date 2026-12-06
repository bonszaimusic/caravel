#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
# Rebuild the published 1.x website (1.2.2) from ITS OWN tag, with ITS OWN tooling.
#
#   web/legacy_v1_site.sh LEGACY_TREE RELEASE_DIR FROZEN_ZIP VERSION OUT [WORK]
#
# LEGACY_TREE  checkout of the 1.x release tag (full history: the W2 stamp pins its public commit), submodules initialised
# RELEASE_DIR  the flat SHA256SUMS inventory of that release, downloaded (no extra files)
# FROZEN_ZIP   Caravel-0.13.0-frozen-site.zip from that release (a separate asset, not in SHA256SUMS)
# OUT          new directory: the 1.x composite (1.x at the root, /v1/, /classic/, /0.13/), exactly as the 1.x Pages job built it
#
# Why a script: the Pages job of 2.x serves 1.x only as the /v1/ archive. An old tag must never be built with newer tooling
# (that is what broke the push run of 2026-12-06: main's web/emu/build.sh against the 1.2.2 sources). Every step below runs the
# scripts of LEGACY_TREE, so the 1.x site stays reproducible byte for byte from the tag. Needs emcc (Emscripten 3.1.64) in PATH,
# Python 3 with Pillow and fonttools, node, git. No network, no deployment, no GitHub write.
set -eu
tree=$(cd "${1:?legacy tree}" && pwd)
rel=$(cd "${2:?release dir}" && pwd)
zip=$(cd "$(dirname "${3:?frozen classic zip}")" && pwd)/$(basename "$3")
VER=${4:?version, e.g. 1.2.2}
out=${5:?output directory (must not exist)}
work=${6:-$(mktemp -d)}
case $VER in 1.*) ;; *) echo "legacy_v1_site: only for 1.x, got $VER" >&2; exit 2;; esac
[ ! -e "$out" ] || { echo "legacy_v1_site: output exists: $out" >&2; exit 2; }
mkdir -p "$work"
work=$(cd "$work" && pwd)
export VER
cd "$tree"
[ "$(git describe --tags --exact-match 2>/dev/null || true)" = "v$VER" ] || \
    git tag --points-at HEAD | grep -qx "v$VER" || echo "legacy_v1_site: note: HEAD is not tagged v$VER (local run)" >&2

python3 web/frozen_classic.py --archive "$zip" --out "$work/classic-frozen"
python3 web/make_site.py "$rel/caravel-$VER.fwsc" "$VER" "$work/unused" --release-dir "$rel" --check-only
python3 - <<'PY'
import sys
sys.path.insert(0, "tools")
import build
build.generate()
diagnostics = build.mmio_check()
for diagnostic in diagnostics:
    print(diagnostic, file=sys.stderr)
if diagnostics:
    raise SystemExit("MMIO checks failed")
PY
EMU_VERSION="v$VER" EMU_PREVIEW=0 sh web/emu/build.sh
rm -f build/emu/tutorial_data.mjs
python3 web/make_site.py "$rel/caravel-$VER.fwsc" "$VER" "$work/base-site" --release-dir "$rel" --emulator build/emu
# Policy B of the 1.x site: the Academy browser files come from the tag itself (the tag is the last 1.x state of main).
python3 web/academy_overlay.py --tag-tree . --main-tree . --site "$work/base-site" --version "$VER"
python3 tests/default_routes_test.py
python3 tests/dual_site_test.py
python3 web/v1_docs.py --source . --commit "$(git rev-parse HEAD)" --site "$work/base-site" --out "$work/v1-site" --published
node web/check_generation_site.mjs "$work/v1-site"
python3 web/dual_site.py --classic "$work/classic-frozen" --v1 "$work/v1-site" --out "$out"
# Verified W2 recovery installer (UBOOT button) on /v1/ only; the default installer gets the identical verified page.
test "$(git hash-object web/hotfix_w2/apply.py)" = 'f8d804c34cea40bc1b2c74361ecdf7356bc75838'
test "$(git hash-object web/hotfix_w2/index_pkg.html)" = '9dd110983422993a0fcd1f651bf8c9720bacb195'
test "$(git hash-object web/hotfix_w2/fm1ota.js)" = '7be5eec30718cce6615c63a388a9deb40c3e1251'
python3 tests/hotfix_w2_test.py
python3 web/hotfix_w2/apply.py --site "$out" --source . --tagged . --version "$VER" --release "$rel" \
    --rollback "$work/w2-rollback-site" --receipt "$work/w2-qa.json"
test -f "$out/webapp/installer/index.html"
cp "$out/v1/webapp/installer/index.html" "$out/webapp/installer/index.html"
cmp "$out/v1/webapp/installer/index.html" "$out/webapp/installer/index.html"
python3 - "$out" <<'PY'
from pathlib import Path
import os, sys
sys.path.insert(0, 'web')
from dual_site import verify_site
out = Path(sys.argv[1])
print('W2 post-overlay verify:', verify_site(out / 'v1', os.environ['VER']))
print('W2 default verify:', verify_site(out, os.environ['VER']))
PY
node web/check_generation_site.mjs "$out/v1"
node web/check_generation_site.mjs "$out"
echo "legacy 1.x site ready: $out (work: $work)"
