#!/bin/bash
# Winning Run: Ghidra (tables + seeds) -> p-code -> lifted C -> build, re-reading the projects tools/import.sh made.
#   N22TOOLS=... [WR_SET=winrun|winrungp|winrun91] winrun/tools/regen.sh [m|s|g]    (all three when no argument; seeds in work/<set>/seeds_<cpu>.txt)
set -e
HERE="$(cd "$(dirname "$0")/.." && pwd)"
ROOT="$(cd "$HERE/.." && pwd)"
. "$HERE/tools/set.sh"
T="${N22TOOLS:?set N22TOOLS to the tools folder (ghidra_12.1.4_PUBLIC, jdk-21.0.12.1+1, work/)}"
TW="$(cygpath -w "$T")"
WORK=$T/work
GH=$T/ghidra_12.1.4_PUBLIC
export JAVA_HOME="$TW\jdk-21.0.12.1+1"
export PATH="$T/jdk-21.0.12.1+1/bin:$PATH"
cp "$ROOT/tools/gen/ghidra/"*.java "$WORK/scripts/"
for c in ${1:-m s g}; do
    cpu_names $c
    touch "$WD/seeds_$c.txt"; cp "$WD/seeds_$c.txt" "$WORK/${p}_seeds.txt"
    ( cd "$WORK" && "$GH/support/analyzeHeadless.bat" "$TW\work" $p -process $p.bin -noanalysis -scriptPath "$TW\work\scripts" \
        -postScript SeedTables.java "$TW\work\\${p}_seeds.txt" \
        -postScript DumpPcode.java "$TW\work\\$p.pcode" > ${p}_regen.log 2>&1 )
    grep -E "DumpPcode:" "$WORK/${p}_regen.log" | sed 's/^INFO *//; s/(GhidraScript).*//'
    cp "$WORK/$p.pcode" "$WD/$p.pcode"
    rm -f "$GEN"/${base}_lifted*.c "$GEN"/${base}_lifted.h
    python -I "$ROOT/tools/gen/lift68k.py" "$(cygpath -m "$WD/$p.pcode")" "$(cygpath -m "$GEN")" $base 4 "$(cygpath -m "$WD/$bin")" | grep -v "untranslated\|CALLOTHER"
done
[ -f "$BUILD/build.ninja" ] && MSYSTEM=MINGW64 /c/msys64/usr/bin/bash.exe -lc "cd '$BUILD' && ninja cs21 2>&1 | grep -E 'error|Linking'"
true
