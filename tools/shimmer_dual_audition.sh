#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")/.."
out=build/shimmer-dual-audition
mkdir -p "$out"
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined,float-cast-overflow -fno-sanitize-recover=all -Ifirmware/src tests/shimmer_dual_test.c -o "$out/dual-test" -lm
"$out/dual-test"
test -f build/gen/felucca_tables.h || { echo 'Generate build/gen in a complete checkout first' >&2; exit 2; }
flags="-O2 -w -ffp-contract=off -Ibuild/gen -Ifirmware/src -DCARAVEL_REVERB_MINIMAL=1 -DCARAVEL_STASIS_EXPAND=1 -DCARAVEL_STASIS2=1 -DFELUCCA_SLICE=0 -DFELUCCA_CPU2=0 -DCARAVEL_SHIMMER_PROBE=1"
cc $flags -DCARAVEL_SHIMMER_DUAL=0 tests/shimmer_engine_audition.c -o "$out/single" -lm
cc $flags -DCARAVEL_SHIMMER_DUAL=1 tests/shimmer_engine_audition.c -o "$out/dual" -lm
printf 'HEAD %s\n' "${SHIMMER_SOURCE_REF:-$(git rev-parse HEAD)}" >"$out/results.txt"
for e in 0 1 2 3 4; do
  for m in 0 1 2 3 4 5; do
    "$out/single" "$out/$e-$m-single.wav" "$e" "$m" >>"$out/results.txt"
    "$out/dual" "$out/$e-$m-dual.wav" "$e" "$m" >>"$out/results.txt"
    cmp "$out/$e-$m-single.wav" "$out/$e-$m-dual.wav"
  done
done
"$out/dual" "$out/music-hall.wav" 1 10 >>"$out/results.txt"
"$out/single" "$out/music-single-reference.wav" 1 11 >>"$out/results.txt"
"$out/dual" "$out/music-single.wav" 1 11 >>"$out/results.txt"
cmp "$out/music-single-reference.wav" "$out/music-single.wav"
"$out/dual" "$out/music-dual.wav" 1 12 >>"$out/results.txt"
if cmp -s "$out/music-single.wav" "$out/music-dual.wav"; then echo 'Dual music unchanged' >&2; exit 1; fi
"$out/single" "$out/stress-single.wav" 0 6 4 >>"$out/results.txt"
"$out/dual" "$out/stress-all-a.wav" 0 6 4 >>"$out/results.txt"
cmp "$out/stress-single.wav" "$out/stress-all-a.wav"
SHIMMER_TEST_DUAL=1 "$out/dual" "$out/stress-dual.wav" 0 6 4 >>"$out/results.txt"
cat "$out/results.txt"
