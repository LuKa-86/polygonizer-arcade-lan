#!/bin/bash
# The Linux and macOS release builds (GitHub Actions, .github/workflows/release.yml), from a checkout plus the private bundle that
# tools/release/make_inputs.py made on the Windows build PC:
#
#   tools/release/build_all.sh <bundle folder>     (the folder holding inputs/ and placeholders.txt)
#
# 1. the translated programs (gen/) go into place; 2. the ROM pieces some build steps list as inputs get EMPTY stand-ins dated
# 2001 and gen/ is dated now, so no step translates anything again (Make, not Ninja: Ninja reruns a step it has no log for);
# 3. every build in tools/release/builds.txt, one after another. A build that fails is reported and left out of the package.
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
IN="$(cd "${1:?usage: tools/release/build_all.sh <bundle folder>}" && pwd)"
JOBS="${JOBS:-2}"          # a translated game is one big C file per part: gcc needs GBs of memory for each, so few at once

cp -R "$IN/inputs/." "$ROOT/"
n=0
while IFS= read -r p; do
    [ -z "$p" ] && continue
    mkdir -p "$ROOT/$(dirname "$p")"; [ -e "$ROOT/$p" ] || : > "$ROOT/$p"
    touch -t 200101010000 "$ROOT/$p"; n=$((n + 1))
done < "$IN/placeholders.txt"
# Every other file of the checkout is dated 2001 too, so no input of a translation step can look newer than its output (the
# first GitHub build re-translated twelve games, with only the checkout's dates to go on). Sources still compile: no object exists yet.
find "$ROOT" -path "$ROOT/.git" -prune -o -type f ! -path '*/gen/*' -exec touch -t 200101020000 {} +
find "$ROOT" -path "$ROOT/.git" -prune -o -path '*/gen/*' -type f -exec touch {} +
echo "bundle in place: $n stand-ins"

ok=0; bad=0; : > "$ROOT/build-results.txt"
while IFS='|' read -r src bdir opts; do
    case "$src" in ''|\#*) continue ;; esac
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
