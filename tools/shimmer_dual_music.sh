#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Reproducible private DUAL Hall / Single / Dual takes plus emulator presets.
set -eu
root=$(CDPATH='' cd -- "$(dirname "$0")/.." && pwd)
out=${1:-"$root/build/shimmer-dual-music"}
mkdir -p "$out/audio" "$out/projects"
out=$(CDPATH='' cd -- "$out" && pwd)
cd "$root"
flags="-DCARAVEL_UX_CAPTURE=1 -DCARAVEL_FORMAT2=1 -DCARAVEL_SLIM=1 -DCARAVEL_UX_LAYERS=1 -DCARAVEL_UX_EVOLVE=1 -DCARAVEL_ELASTIC_P1=1 -DCARAVEL_ELASTIC_PLAYABLE=1 -DFELUCCA_RANDOM_MORPH=1 -DCARAVEL_REVERB_MINIMAL=1 -DCARAVEL_STASIS_EXPAND=1 -DCARAVEL_STASIS2=1 -DCARAVEL_STASIS_SCOPE_V6=1 -DCARAVEL_UX_BUILD_FX_PLAY_STYLE=1 -DFELUCCA_HOME_PERF=1 -DFELUCCA_PAIR_MORPH=1 -DFELUCCA_PERF_HW=1 -DCARAVEL_ACTION_BANKS=1 -DFELUCCA_CPU2=0 -DCARAVEL_SHIMMER_PROBE=1 -DCARAVEL_SHIMMER_DUAL=1"
# shellcheck disable=SC2086
cc -O2 -w -std=gnu99 -ffp-contract=off -Ibuild/gen -Ifirmware/src $flags tests/shimmer_dual_music.c -o "$out/dual-render" -lm
run="$out/dual-render"
cd "$out"
"$run" projects projects/dual-demo-bank.nor
for scene in 0 1 2 3; do
    "$run" "$scene" 0 2 "audio/$scene-dry.wav"
    for mode in 0 1 2; do
        "$run" "$scene" "$mode" 0 "audio/$scene-$mode-mix.wav"
        "$run" "$scene" "$mode" 1 "audio/$scene-$mode-wet.wav"
    done
    for mode in 3 4; do "$run" "$scene" "$mode" 1 "audio/$scene-$mode-wet.wav"; done
done
python3 "$root/tools/shimmer_dual_compare.py" > music-levels.log
for name in DUAL-vs-Single-vs-Hall DUAL-vs-Single-vs-Hall-Wet-Pegelabgleich; do
    ffmpeg -y -hide_banner -loglevel error -i "audio/$name.wav" -b:a 256k "audio/$name.mp3"
done
node "$root/tools/shimmer_dual_demos.mjs"
