#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")/.."
out=build/fx-arch-check
mkdir -p "$out"
flags="-std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -ffp-contract=off -Ifirmware/src -fsanitize=undefined,float-cast-overflow -fno-sanitize-recover=all"
cc $flags tests/fx_arch_wire_test.c -o "$out/wire"
"$out/wire"
cc $flags -DCARAVEL_FX_ARCH_V2=1 tests/shimmer_pool_test.c -lm -o "$out/pool"
"$out/pool"
cc $flags -DCARAVEL_FX_ARCH_V2=0 tests/shimmer_pool_ab.c -lm -o "$out/inline"
cc $flags -DCARAVEL_FX_ARCH_V2=1 tests/shimmer_pool_ab.c -lm -o "$out/pooled"
"$out/inline" > "$out/inline.pcm"
"$out/pooled" > "$out/pooled.pcm"
cmp "$out/inline.pcm" "$out/pooled.pcm"
echo "Inline/pooled pitch PCM parity PASS"
