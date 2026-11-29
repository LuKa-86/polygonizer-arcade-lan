#!/bin/bash
# Winning Run: a FRESH Ghidra project for each 68000 program (master, slave, GPU) of one set, then lifted C. Later rounds: tools/regen.sh.
#   N22TOOLS=... [WR_SET=winrun|winrungp|winrun91] winrun/tools/import.sh [m|s|g]     (all three when no argument)
set -e
HERE="$(cd "$(dirname "$0")/.." && pwd)"
ROOT="$(cd "$HERE/.." && pwd)"
. "$HERE/tools/set.sh"
# the tools folder: ghidra_12.1.4_PUBLIC, jdk-21.0.12.1+1 and the Ghidra project folder work/ (e.g. N22TOOLS=/d/Games/Emulation/n22tools)
T="${N22TOOLS:?set N22TOOLS to the tools folder (ghidra_12.1.4_PUBLIC, jdk-21.0.12.1+1, work/)}"
TW="$(cygpath -w "$T")"
WORK=$T/work
GH=$T/ghidra_12.1.4_PUBLIC
export JAVA_HOME="$TW\jdk-21.0.12.1+1"
export PATH="$T/jdk-21.0.12.1+1/bin:$PATH"
cp "$ROOT/tools/gen/ghidra/"*.java "$WORK/scripts/"
python -I "$HERE/tools/bins.py" "$ROMS" "$SET" "$WD"
mkdir -p "$GEN"
for c in ${1:-m s g}; do
    cpu_names $c
    cp "$WD/$bin" "$WORK/$p.bin"
    touch "$WD/seeds_$c.txt"; cp "$WD/seeds_$c.txt" "$WORK/${p}_seeds.txt"
    rm -rf "$WORK/$p.gpr" "$WORK/$p.rep"
    ( cd "$WORK" && "$GH/support/analyzeHeadless.bat" "$TW\work" $p -import "$TW\work\\$p.bin" \
        -loader BinaryLoader -processor 68000:BE:32:MC68020 -scriptPath "$TW\work\scripts" -preScript SeedVectors.java \
        -postScript SeedTables.java "$TW\work\\${p}_seeds.txt" \
        -postScript DumpPcode.java "$TW\work\\$p.pcode" > ${p}_import.log 2>&1 )
    grep -E "SeedTables:|DumpPcode:" "$WORK/${p}_import.log" | sed 's/^INFO *//; s/(GhidraScript).*//'
    cp "$WORK/$p.pcode" "$WD/$p.pcode"
    rm -f "$GEN"/${base}_lifted*.c "$GEN"/${base}_lifted.h
    python -I "$ROOT/tools/gen/lift68k.py" "$(cygpath -m "$WD/$p.pcode")" "$(cygpath -m "$GEN")" $base 4 "$(cygpath -m "$WD/$bin")" | grep -v "untranslated\|CALLOTHER"
done
