#!/bin/bash
# Final Furlong 2: a FRESH Ghidra project from the game program (tools/make_prog.py's prog.bin at 0x80000000), then its raw p-code
# (finfurl2.pcode) for the MIPS translator. Arg: the ROM folder (MAME's finfurl2 files, unzipped; default extracted/ as build.sh fills it).
# Windows (MSYS2) or Linux:  export N22TOOLS=<the folder with ghidra_12.1.4_PUBLIC (+ jdk-21.0.12.1+1 on Windows) and work/>
set -e
HERE="$(cd "$(dirname "$0")/.." && pwd)"
. "$HERE/tools/env.sh"
ROMS="${1:-$HERE/extracted/roms}"
ls "$ROMS"/ffs2vera.ic2 >/dev/null 2>&1 || ROMS="$HERE/extracted"      # (loose chips straight in extracted/ work too)
mkdir -p "$HERE/extracted"
$PY -I "$HERE/tools/make_prog.py" "$ROMS" "$HERE/extracted"
$PY -I "$HERE/tools/scan_seeds.py" "$HERE/extracted" "$HERE/extracted/seeds_static.txt"
cp "$HERE/extracted/prog.bin" "$WORK/finfurl2_prog.bin"
cp "$HERE/extracted/nmon.bin" "$WORK/finfurl2_nmon.bin"
cp "$HERE/../tools/gen/ghidra/"*.java "$WORK/scripts/"
touch "$HERE/seeds.txt"; { cat "$HERE/extracted/prog_entry.txt"; cat "$HERE/extracted/seeds_static.txt"
  tr -d '\r' < "$HERE/seeds.txt" | awk "NF == 1"; } > "$WORK/f2_seeds.txt"
rm -rf "$WORK/finfurl2.gpr" "$WORK/finfurl2.rep"
( cd "$WORK" && "$HEADLESS" "$WW" finfurl2 -import "$WW${SEP}finfurl2_prog.bin" \
    -loader BinaryLoader -loader-baseAddr 0x80000000 -processor MIPS:BE:64:64-32addr -scriptPath "$WW${SEP}scripts" \
    -preScript SeedMips.java "$WW${SEP}f2_seeds.txt" "block:BFC00000:$WW${SEP}finfurl2_nmon.bin" \
    -postScript DumpPcode.java "$WW${SEP}finfurl2.pcode" > f2_import.log 2>&1 ) || { echo "Ghidra failed: see $WORK/f2_import.log"; tail -5 "$WORK/f2_import.log"; exit 1; }
grep -E "SeedMips:|DumpPcode:" "$WORK/f2_import.log" | sed 's/^INFO *//; s/(GhidraScript).*//'
cp "$WORK/finfurl2.pcode" "$HERE/finfurl2.pcode"
