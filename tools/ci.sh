#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Local replacement for the GitHub checks (no Actions minutes for private repos).
#   tools/ci.sh quick      metadata checks + 4 host shards, about 4-5 min (once before handing work over)
#   tools/ci.sh pr         all 8 shards, about 16-17 min (before a pull request)
#   tools/ci.sh release    full gate with fuzz seeds    (before a release)
#   tools/ci.sh help       this text (also -h, --help); needs no Docker
#   tools/ci.sh shard A,B  only the named host shards (e.g. ui_storage, about 2 min): intermediate check of one change
# Output: one line on success; on failure only the failed steps and 15 lines of context.
# Full log: build/ci.log. A run on an unchanged tree is answered from build/ci-cache.
# Needs Docker and firmware/engines. docker_validate cannot see a git worktree's .git, so in a worktree the
# current tree (committed, changed and new files) is copied into a scratch clone in build/ci-clone and run there.
set -u
cd "$(dirname "$0")/.."
mode=${1:-quick}
case "$mode" in
    help|-h|--help) sed -n '3,/^set -u/{/^set -u/!s/^# \{0,1\}//p;}' "$0"; exit 0 ;;
    shard)   gate=${2:-}
             case "$gate" in ""|*[!a-z0-9_,]*) echo "usage: tools/ci.sh shard NAME[,NAME...]   (shard names of validate-format2.yml)" >&2; exit 2 ;; esac ;;
    quick)   gate=storage_usb,synthesis_midi,ui_storage,effects ;;
    pr)      gate=fast ;;
    release) gate=all ;;
    *) echo "usage: tools/ci.sh quick|pr|release|shard NAME[,NAME]|help" >&2; exit 2 ;;
esac
die() { echo "CI $mode NOT RUN: $1" >&2; exit 3; }

docker info >/dev/null 2>&1 || die "Docker is not running"
[ -n "$(ls -A firmware/engines 2>/dev/null)" ] || die "firmware/engines is empty (git submodule update --init)"
if [ -z "${PYTHON:-}" ]; then
    for p in /opt/homebrew/bin/python3 python3; do command -v "$p" >/dev/null 2>&1 && { PYTHON=$p; break; }; done
fi
export PYTHON

if [ -f .git ]; then
    # Worktree: mirror it into a self-contained scratch clone (no alternates: the container cannot see host paths).
    # No --local: git then hardlinks where it can and copies across filesystems (e.g. separate sandbox mounts).
    wt=$PWD; clone=$wt/build/ci-clone; head=$(git rev-parse HEAD)
    mkdir -p build
    if [ ! -d "$clone/.git" ]; then
        git clone -q --no-checkout "$(git rev-parse --git-common-dir)" "$clone" || die "cannot create build/ci-clone"
    fi
    git -C "$clone" cat-file -e "$head^{commit}" 2>/dev/null \
        || git -C "$clone" fetch -q "$(git rev-parse --git-common-dir)" "$head" 2>/dev/null \
        || git -C "$clone" fetch -q "$(git rev-parse --git-common-dir)" '+refs/heads/*:refs/remotes/src/*' \
        || die "cannot copy commit $head into build/ci-clone"
    git -C "$clone" checkout -q -f --detach "$head" && git -C "$clone" clean -fdq || die "cannot check out $head in build/ci-clone"
    git ls-files -co --exclude-standard -z | tar -c --exclude .git --null -T - -f - 2>/dev/null | tar -x -C "$clone"
    git ls-files -d -z | (cd "$clone" && xargs -0 rm -f 2>/dev/null)
    (cd "$clone" && tools/ci.sh "$@")
    rc=$?
    cp "$clone/build/ci.log" "$clone/build/ci-meta.log" "$clone/build/ci-result.json" build/ 2>/dev/null
    exit $rc
fi

mkdir -p build/ci-cache
label=$mode; [ "$mode" = shard ] && label="shard:$gate"; cfile=$mode; [ "$mode" = shard ] && cfile="shard-$gate"
# Key of the tree under test: commit, tracked changes and untracked files (build/ is ignored).
key=$({ git rev-parse HEAD; git diff HEAD; git ls-files -o --exclude-standard -z | xargs -0 shasum 2>/dev/null; echo "$gate"; } | shasum | cut -c1-16)
if [ "$(cut -d' ' -f1 "build/ci-cache/$cfile" 2>/dev/null)" = "$key" ]; then
    echo "CI $label OK (cached, $(cut -d' ' -f2- "build/ci-cache/$cfile"))"; exit 0
fi

start=$(date +%s)
# The python checks of .github/workflows/ci.yml (source and release metadata), taken from the workflow itself.
: > build/ci-meta.log
if [ -f .github/workflows/ci.yml ]; then
    while read -r line; do
        # shellcheck disable=SC2086
        set -- $line; shift
        "$PYTHON" "$@" >> build/ci-meta.log 2>&1 || {
            echo "CI $label FAILED: metadata check '$line' (build/ci-meta.log)" >&2
            tail -8 build/ci-meta.log | cut -c1-200 >&2; exit 1; }
    done < <(grep -E '^[[:space:]]+python3 ' .github/workflows/ci.yml | sed 's/^ *//')
fi
tools/docker_validate.sh host "$gate" > build/ci.log 2>&1
rc=$?
secs=$(( $(date +%s) - start ))

# The wrapper's own exit code is not trusted: every reported step must be exit_code 0 and there must be some.
verdict=$("$PYTHON" - build/ci.log <<'PY'
import json, sys
steps, bad = [], []
for line in open(sys.argv[1], errors="replace"):
    if line.startswith('{"step"'):
        try:
            j = json.loads(line)
        except ValueError:
            continue
        steps.append(j["step"])
        if j.get("exit_code") != 0:
            bad.append(j["step"])
print(("FAIL " + ",".join(bad)) if bad else ("OK %d" % len(steps)) if steps else "FAIL no-steps-reported")
PY
)

# A run over the wrapper's time budget is a warning, never a failure (owner rule 2026-11-28).
budget_warn=""
if [ "$rc" -ne 0 ] && grep -q '^FAIL: time budget exceeded' build/ci.log \
        && ! grep '^FAIL:' build/ci.log | grep -qv 'time budget exceeded'; then
    rc=0; budget_warn=" [WARN: over time budget]"
fi

if [ "$rc" -eq 0 ] && [ "${verdict%% *}" = OK ]; then
    printf '%s %s\n' "$key" "${verdict#OK } steps, ${secs}s, $(git rev-parse --short HEAD)" > "build/ci-cache/$cfile"
    cat > build/ci-result.json <<EOF
{"mode": "$label", "commit": "$(git rev-parse HEAD)", "dirty": $( [ -n "$(git status --porcelain --untracked-files=no)" ] && echo true || echo false ), "steps": ${verdict#OK }, "seconds": $secs}
EOF
    echo "CI $label OK: ${verdict#OK } steps, ${secs}s${budget_warn} (build/ci-result.json)"
    # keep the three newest validation run folders
    ls -dt build/docker-validate/*/ 2>/dev/null | tail -n +4 | xargs rm -rf 2>/dev/null
    exit 0
fi

rm -f "build/ci-cache/$cfile"
echo "CI $label FAILED (${secs}s, wrapper rc=$rc, ${verdict}); full log build/ci.log" >&2
grep -E 'error:|RuntimeError:|AssertionError|FAIL(ED)?:? ' build/ci.log | grep -v '^{' | head -6 | cut -c1-200 >&2
n=$(grep -n '^##### FAILED' build/ci.log | head -1 | cut -d: -f1)
if [ -n "${n:-}" ]; then
    echo "--- context" >&2
    sed -n "$(( n > 10 ? n - 10 : 1 )),${n}p" build/ci.log | cut -c1-200 >&2
else
    tail -15 build/ci.log | cut -c1-200 >&2
fi
exit 1
