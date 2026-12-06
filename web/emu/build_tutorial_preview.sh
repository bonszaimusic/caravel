#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
# Local-only Caravel 1.1 tutorial preview. This does not flash, package, publish or deploy; the full 10-stage data is PRIVATE QA ONLY.
# The normal emu build reads a legacy v1.0.0 fallback from felucca.c; the actual
# release workflow overrides it to v1.1.0. Match that override for the preview.
set -eu
cd "$(dirname "$0")/../.."
if [ ! -f build/gen/felucca_tables.h ]; then
  echo 'Generate build/gen first (see BUILDING.md and web/emu/build.sh).' >&2
  exit 1
fi
command -v emcc >/dev/null 2>&1 || {
  echo 'Emscripten emcc is required.' >&2
  exit 1
}
EMU_VERSION=v1.1.0 EMU_PREVIEW=1 EMU_ACADEMY_PRIVATE=1 sh web/emu/build.sh
echo 'Caravel 1.1 tutorial preview: build/emu/index.html (v1.1.0 preview)'
