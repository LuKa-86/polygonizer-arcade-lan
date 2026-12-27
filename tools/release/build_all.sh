#!/bin/bash
# The Linux and macOS release builds (GitHub Actions, .github/workflows/release.yml), from a checkout plus the private bundle that
# tools/release/make_inputs.py made on the Windows build PC:
#
#   tools/release/build_all.sh <bundle folder>     (the folder holding inputs/ and placeholders.txt)
#
# 1. the ROM pieces some build steps list as inputs get EMPTY stand-ins; 2. the checkout is dated 2001 and the translated programs
# (gen/) go into place dated now, so no step translates anything again (Make, not Ninja: Ninja reruns a step it has no log for);
# 3. every build in tools/release/builds.txt, one after another. A build that fails is reported and left out of the package.
# SHARD=k/n builds only every n-th of them, from the k-th (0..n-1): the workflow gives each of its n machines one share.
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
IN="$(cd "${1:?usage: tools/release/build_all.sh <bundle folder>}" && pwd)"
JOBS="${JOBS:-2}"          # a translated game is one big C file per part: gcc needs GBs of memory for each, so few at once

n=0
while IFS= read -r p; do
    [ -z "$p" ] && continue
    mkdir -p "$ROOT/$(dirname "$p")"; [ -e "$ROOT/$p" ] || : > "$ROOT/$p"
    n=$((n + 1))
done < "$IN/placeholders.txt"
# Every file of the checkout (stand-ins included) is dated 2001, THEN the bundle is copied in - cp without -p dates its files now -
# so no input of a translation step can look newer than its output. Not by folder name: tools/gen/ holds the translators and
# several games keep tracked files in their gen/ (the second GitHub build re-translated seven games that way).
find "$ROOT" -path "$ROOT/.git" -prune -o -type f -exec touch -t 200101020000 {} +
cp -R "$IN/inputs/." "$ROOT/"
echo "bundle in place: $n stand-ins"

SHARD="${SHARD:-0/1}"; k="${SHARD%/*}"; of="${SHARD#*/}"; i=0
ok=0; bad=0; : > "$ROOT/build-results.txt"
while IFS='|' read -r src bdir opts; do
    case "$src" in ''|\#*) continue ;; esac
    i=$((i + 1)); [ $(( (i - 1) % of )) -eq "$k" ] || continue
    t0=$(date +%s)
    # shellcheck disable=SC2086
    if cmake -S "$ROOT/$src" -B "$ROOT/$bdir" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release -DPORTABLE=ON $opts > "$ROOT/$bdir.log" 2>&1 \
       && cmake --build "$ROOT/$bdir" -j "$JOBS" >> "$ROOT/$bdir.log" 2>&1; then
        echo "ok      $bdir ($(( $(date +%s) - t0 )) s)" | tee -a "$ROOT/build-results.txt"; ok=$((ok + 1))
    else
        echo "FAILED  $bdir" | tee -a "$ROOT/build-results.txt"; bad=$((bad + 1))
        grep -m8 -E 'error|Error|undefined reference|ld: ' "$ROOT/$bdir.log" | cut -c1-300 | sed 's/^/        /' | tee -a "$ROOT/build-results.txt"
        # why Make wanted to remake a translated file (it never should: see the dates above)
        ( cd "$ROOT/$bdir" && make -n -d 2>/dev/null | grep -E "is newer than target|does not exist" | grep '/gen/' | sort -u | head -6 ) \
            | cut -c1-300 | sed 's/^/        why: /' | tee -a "$ROOT/build-results.txt"
    fi
done < "$ROOT/tools/release/builds.txt"
echo "$ok built, $bad failed"
[ "$bad" -eq 0 ]   # ponytail: any failure stops the job before the upload; a package missing games needs its notes changed by hand first
