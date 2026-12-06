#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")/.."
test -f build/gen/felucca_tables.h || { echo 'Generate build/gen in a complete checkout first' >&2; exit 2; }
out=build/shimmer-audition
mkdir -p "$out"
rm -f "$out"/*.wav "$out"/results.txt
printf 'HEAD %s\n' "${SHIMMER_SOURCE_REF:-$(git rev-parse HEAD)}"
flags="-O2 -w -ffp-contract=off -Ibuild/gen -Ifirmware/src -DCARAVEL_REVERB_MINIMAL=1 -DCARAVEL_STASIS_EXPAND=1 -DCARAVEL_STASIS2=1 -DFELUCCA_SLICE=0 -DFELUCCA_CPU2=0"
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined,float-cast-overflow -fno-sanitize-recover=all -Ifirmware/src tests/shimmer_probe_test.c -o "$out/dsp-test" -lm
"$out/dsp-test"
cc $flags -DCARAVEL_SHIMMER_PROBE=0 tests/shimmer_engine_audition.c -o "$out/baseline" -lm
cc $flags -DCARAVEL_SHIMMER_PROBE=1 tests/shimmer_engine_audition.c -o "$out/candidate" -lm
for e in 0 1 2 3 4; do
  "$out/baseline" "$out/${e}-reference.wav" "$e" 0 >>"$out/results.txt"
  for m in 0 1 2 3 4 5; do
    "$out/candidate" "$out/${e}-${m}.wav" "$e" "$m" >>"$out/results.txt"
  done
  cmp "$out/${e}-reference.wav" "$out/${e}-0.wav"
  cmp "$out/${e}-reference.wav" "$out/${e}-1.wav"
  cmp "$out/${e}-reference.wav" "$out/${e}-5.wav"
  for m in 2 3 4; do
    if cmp -s "$out/${e}-reference.wav" "$out/${e}-${m}.wav"; then
      echo "SHIMMER has no effect in engine $e mode $m" >&2; exit 1
    fi
  done
done
"$out/baseline" "$out/stress-4tracks-reference.wav" 0 7 >>"$out/results.txt"
"$out/candidate" "$out/stress-4tracks-off.wav" 0 7 >>"$out/results.txt"
cmp "$out/stress-4tracks-reference.wav" "$out/stress-4tracks-off.wav"
for m in 8 9; do
  "$out/candidate" "$out/stress-bypass-$m.wav" 0 "$m" >>"$out/results.txt"
  cmp "$out/stress-4tracks-reference.wav" "$out/stress-bypass-$m.wav"
done
for tracks in 1 2 3 4; do
  "$out/candidate" "$out/stress-${tracks}tracks.wav" 0 6 "$tracks" >>"$out/results.txt"
  if [ "$tracks" != 4 ]; then
    "$out/candidate" "$out/stress-${tracks}tracks-off.wav" 0 7 "$tracks" >>"$out/results.txt"
  fi
done
cat "$out/results.txt"
