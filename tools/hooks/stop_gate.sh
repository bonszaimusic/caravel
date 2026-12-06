#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Stop hook: before a session ends, run `tools/ci.sh quick` if sources changed. Exit 2 sends the short failure
# report back to the session; a second stop attempt in the same turn always passes (no endless loop).
set -u
input=$(cat)
case "$input" in *'"stop_hook_active":true'*|*'"stop_hook_active": true'*) exit 0 ;; esac
cd "$(dirname "$0")/../.." 2>/dev/null || exit 0
[ -x tools/ci.sh ] || exit 0
# Only when sources, tests or tools differ from HEAD.
[ -n "$(git status --porcelain -- firmware tests tools web build.sh 2>/dev/null)" ] || exit 0
out=$(tools/ci.sh quick 2>&1)
rc=$?
[ "$rc" -eq 0 ] && exit 0
[ "$rc" -eq 3 ] && exit 0      # not run (Docker down etc.): report, do not block
printf '%s\n' "$out" >&2
exit 2
