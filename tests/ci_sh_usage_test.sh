#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Usage checks of tools/ci.sh (argument handling only: no Docker, no network).
#   sh tests/ci_sh_usage_test.sh
cd "$(dirname "$0")/.." || exit 1
ci=tools/ci.sh
fail=0
check() { # name expected_rc [needle] -- command...
    name=$1; want=$2; needle=$3; shift 4
    out=$("$@" 2>&1); rc=$?
    if [ "$rc" != "$want" ]; then echo "FAIL $name: exit $rc, expected $want"; fail=1; return; fi
    if [ -n "$needle" ]; then case $out in *"$needle"*) ;; *) echo "FAIL $name: output lacks '$needle'"; fail=1; return ;; esac; fi
    echo "ok   $name"
}
for h in help -h --help; do check "$h" 0 shard -- "$ci" "$h"; done
check "unknown mode" 2 usage -- "$ci" bogus
check "shard without name" 2 usage -- "$ci" shard
check "shard bad name" 2 usage -- "$ci" shard 'Bad Name'
exit $fail
