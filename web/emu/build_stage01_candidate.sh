#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Builds a PRIVATE LOCAL CANDIDATE carrying only approved Stage 01 curriculum.
# This never pushes, publishes, deploys, uploads or modifies physical firmware.
set -eu
cd "$(dirname "$0")/../.."
if [ ! -f build/gen/felucca_tables.h ]; then
  echo "Generate build/gen first (see BUILDING.md)." >&2
  exit 1
fi
command -v node >/dev/null 2>&1 || { echo "node required" >&2; exit 1; }
EMU_VERSION=v1.1.0 EMU_PREVIEW=1 EMU_ACADEMY=1 EMU_ACADEMY_PRIVATE=0 EMU_ACADEMY_RELEASED=1 sh web/emu/build.sh
node web/emu/public_academy_test.mjs build/emu/tutorial_data.mjs 1
rm -rf build/emu-stage01-candidate
cp -R build/emu build/emu-stage01-candidate
echo "Stage-01-only local public-layout candidate: build/emu-stage01-candidate/"
echo "NOT LIVE: requires browser/WASM, resume + save/reload QA and owner's final publication approval."
