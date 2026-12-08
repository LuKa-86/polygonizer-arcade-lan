#!/bin/bash
# 500 GP: a FRESH Ghidra project from the game program (tools/make_prog.py's prog.bin at 0x80000000), then its raw p-code
# (gp500.pcode) for the MIPS translator. Arg: the ROM folder (MAME's 500gp files, unzipped; default extracted/ as build.sh fills it).
# Windows (MSYS2) or Linux:  export N22TOOLS=<the folder with ghidra_12.1.4_PUBLIC (+ jdk-21.0.12.1+1 on Windows) and work/>
set -e
HERE="$(cd "$(dirname "$0")/.." && pwd)"
. "$HERE/tools/env.sh"
ROMS="${1:-$HERE/extracted/roms}"
[ -f "$ROMS/5gp3verc.2" ] || ROMS="$HERE/extracted"      # (loose chips straight in extracted/ work too)
mkdir -p "$HERE/extracted"
$PY -I "$HERE/tools/make_prog.py" "$ROMS" "$HERE/extracted"
$PY -I "$HERE/tools/scan_switches.py" "$HERE/extracted" "$HERE/extracted/switches.txt"
$PY -I "$HERE/tools/scan_seeds.py" "$HERE/extracted" "$HERE/extracted/seeds_static.txt"
cp "$HERE/extracted/switches.txt" "$WORK/gp_switches.txt"
cp "$HERE/extracted/prog.bin" "$WORK/gp500_prog.bin"
cp "$HERE/extracted/nmon.bin" "$WORK/gp500_nmon.bin"
cp "$HERE/../tools/gen/ghidra/"*.java "$WORK/scripts/"
touch "$HERE/seeds.txt"; { cat "$HERE/extracted/prog_entry.txt"; cat "$HERE/extracted/seeds_static.txt"; cat "$HERE/seeds.txt"; } > "$WORK/gp_seeds.txt"
rm -rf "$WORK/gp500.gpr" "$WORK/gp500.rep"
( cd "$WORK" && "$HEADLESS" "$WW" gp500 -import "$WW${SEP}gp500_prog.bin" \
    -loader BinaryLoader -loader-baseAddr 0x80000000 -processor MIPS:BE:64:64-32addr -scriptPath "$WW${SEP}scripts" \
    -preScript SeedMips.java "$WW${SEP}gp_seeds.txt" "block:BFC00000:$WW${SEP}gp500_nmon.bin" \
    -postScript FixSwitches.java "$WW${SEP}gp_switches.txt" \
    -postScript DumpPcode.java "$WW${SEP}gp500.pcode" > gp_import.log 2>&1 ) || { echo "Ghidra failed: see $WORK/gp_import.log"; tail -5 "$WORK/gp_import.log"; exit 1; }
grep -E "SeedMips:|FixSwitches:|DumpPcode:" "$WORK/gp_import.log" | sed 's/^INFO *//; s/(GhidraScript).*//'
cp "$WORK/gp500.pcode" "$HERE/gp500.pcode"
