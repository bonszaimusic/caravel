#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
# Build the complete Pages site: the current 2.x release at the root, the 1.x archive under /v1/, frozen Classic under
# /classic/ and /0.13/. The Pages workflow and a local (docker) run use exactly this script.
#
#   web/pages_site.sh CONTENT CUR_TREE CUR_REL VER DOCS_COMMIT LEG_TREE LEG_REL LEG_ZIP LEG_VER OUT WORK
#
# CONTENT      checkout of main (full history): composition scripts, tests and the pins; NOT used to build any release
# CUR_TREE     checkout of the 2.x release tag; its own web/emu/build.sh and web/make_site.py build and verify the site
# CUR_REL      flat download of that release (SHA256SUMS inventory)
# DOCS_COMMIT  pinned commit of the guides (empty: the release commit itself)
# LEG_TREE     checkout of the pinned 1.x tag, LEG_REL its release download, LEG_ZIP its Caravel-0.13.0-frozen-site.zip
# OUT          new directory, the site; WORK a scratch directory
# Needs emcc (Emscripten 3.1.64) in PATH, Python 3 with Pillow and fonttools, node, git. No deployment, no GitHub write.
# The 1.x site is built by web/legacy_v1_site.sh with the tooling of ITS tag; the current one by the tooling of ITS tag.
# Only the composition (dual_site.py --current, default_routes.py), the guides (v2_docs.py), the emulator preparation
# (emulator_academy.py), the installer text correction (installer_texts.py), the user manual (manual_site.py, /manual/),
# its links (manual_links.py), the redirects of the old guides into it (guide_redirects.py) and the 1.x banner of the
# frozen Academy under /v1/ (v1_academy_banner.py) come from CONTENT.
set -eu
abs() { (cd "$1" && pwd); }
content=$(abs "${1:?content}"); cur=$(abs "${2:?current tree}"); curnote=$(abs "${3:?current release dir}")
VER=${4:?version}; docs=${5:-}
leg=$(abs "${6:?legacy tree}"); legrel=$(abs "${7:?legacy release dir}"); legzip=${8:?legacy frozen zip}; legver=${9:?legacy version}
out=${10:?output}; work=${11:?work dir}
case $VER in [2-9].*) ;; *) echo "pages_site: the default site needs a 2.x release, got $VER" >&2; exit 2;; esac
[ ! -e "$out" ] || { echo "pages_site: output exists: $out" >&2; exit 2; }
mkdir -p "$work"; work=$(abs "$work")
rel_commit=$(git -C "$cur" rev-parse HEAD)
[ -n "$docs" ] || docs=$rel_commit

# 1. The composition and page tests (CONTENT), before anything is built.
for t in default_routes_test dual_site_test v2_docs_test emulator_academy_test installer_texts_test pages_plan_test manual_links_test guide_redirects_test v1_academy_banner_test; do
    python3 "$content/tests/$t.py"
done

# 2. The current release: verified inputs, its own emulator build (with the label of the release), Academy off and FX probe
#    panel hidden, site, guides, corrected installer texts.
(
    cd "$cur"
    python3 web/make_site.py "$curnote/caravel-$VER.fwsc" "$VER" "$work/unused" --release-dir "$curnote" --check-only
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
    python3 "$content/web/emulator_academy.py" build/emu
    python3 web/make_site.py "$curnote/caravel-$VER.fwsc" "$VER" "$work/current-base" --release-dir "$curnote" --emulator build/emu
)
python3 "$content/web/v2_docs.py" --site "$work/current-base" --source "$content" --release-commit "$rel_commit" \
    --docs-commit "$docs" --out "$work/current-site"
# The installer template of the tag still speaks of 1.x / 1.0.0: correct only those texts (pinned template blob, guard untouched).
python3 "$content/web/installer_texts.py" --site "$work/current-site" --version "$VER" \
    --template-blob "$(git -C "$cur" hash-object web/index_pkg.html)" --receipt "$work/installer-texts.json"
node "$content/web/check_generation_site.mjs" "$work/current-site"

# 3. The 1.x archive from its own tag, with its own tooling.
sh "$content/web/legacy_v1_site.sh" "$leg" "$legrel" "$legzip" "$legver" "$work/legacy-site" "$work/legacy-work"

# 4. Composition: 2.x default, 1.x archive, frozen Classic. dual_site re-verifies every input and the assembled default.
python3 "$content/web/dual_site.py" --classic "$work/legacy-work/classic-frozen" --v1 "$work/legacy-site/v1" \
    --current "$work/current-site" --out "$out"

# 5. The user manual under /manual/, from CONTENT's docs/manual (the chapters the gate checks), with the release label of
#    the newest released CHANGELOG heading. Its own --check fails the build on a dead link inside the manual or a broken view
#    switch. The archives (/v1/, /classic/, /0.13/) are not touched.
[ ! -e "$out/manual" ] || { echo "pages_site: the composed site already has /manual/" >&2; exit 2; }
python3 "$content/web/manual_site.py" --out "$out/manual" --release --check
# The manual is linked prominently: a highlighted MANUAL entry in the headers of landing page, emulator, installer and editor,
# a banner on the landing page (the guides link it from v2_docs.py); every link into /manual/ must resolve.
python3 "$content/web/manual_links.py" "$out"
# The manual replaced the old guides: every /tutorials/ page of the table in web/guide_redirects.py redirects to a manual
# chapter or section that exists in the manual just built (or stays with the outdated banner).
python3 "$content/web/guide_redirects.py" "$out"
# The 1.x Academy is frozen (owner decision 2026-12-12): the /v1/ emulator says on top that its lessons show Caravel 1.x and
# links the manual and the current emulator. Fail-closed on a page that is not the 1.x emulator.
python3 "$content/web/v1_academy_banner.py" "$out"
node "$content/web/check_generation_site.mjs" "$out"
node "$content/web/check_generation_site.mjs" "$out/v1"
echo "pages site ready: $out (current $VER, archive $legver, manual, work $work)"
