#!/bin/bash
# Race On!: a FRESH Ghidra project from the game program (tools/make_prog.py's prog.bin at 0x80000000), then its raw p-code
# (raceon.pcode) for the MIPS translator. Arg: the ROM folder (MAME's raceon files, unzipped; default extracted/ as build.sh fills it).
# Windows (MSYS2) or Linux:  export N22TOOLS=<the folder with ghidra_12.1.4_PUBLIC (+ jdk-21.0.12.1+1 on Windows) and work/>
set -e
HERE="$(cd "$(dirname "$0")/.." && pwd)"
. "$HERE/tools/env.sh"
ROMS="${1:-$HERE/extracted/roms}"
ls "$ROMS"/ro2vera.ic2 >/dev/null 2>&1 || ROMS="$HERE/extracted"      # (loose chips straight in extracted/ work too)
mkdir -p "$HERE/extracted"
$PY -I "$HERE/tools/make_prog.py" "$ROMS" "$HERE/extracted"
$PY -I "$HERE/tools/scan_seeds.py" "$HERE/extracted" "$HERE/extracted/seeds_static.txt"
cp "$HERE/extracted/prog.bin" "$WORK/raceon_prog.bin"
cp "$HERE/extracted/nmon.bin" "$WORK/raceon_nmon.bin"
cp "$HERE/../tools/gen/ghidra/"*.java "$WORK/scripts/"
touch "$HERE/seeds.txt"; { cat "$HERE/extracted/prog_entry.txt"; cat "$HERE/extracted/seeds_static.txt"
  tr -d '\r' < "$HERE/seeds.txt" | awk "NF == 1"; } > "$WORK/ro_seeds.txt"
rm -rf "$WORK/raceon.gpr" "$WORK/raceon.rep"
( cd "$WORK" && "$HEADLESS" "$WW" raceon -import "$WW${SEP}raceon_prog.bin" \
    -loader BinaryLoader -loader-baseAddr 0x80000000 -processor MIPS:BE:64:64-32addr -scriptPath "$WW${SEP}scripts" \
    -preScript SeedMips.java "$WW${SEP}ro_seeds.txt" "block:BFC00000:$WW${SEP}raceon_nmon.bin" \
    -postScript DumpPcode.java "$WW${SEP}raceon.pcode" > ro_import.log 2>&1 ) || { echo "Ghidra failed: see $WORK/ro_import.log"; tail -5 "$WORK/ro_import.log"; exit 1; }
grep -E "SeedMips:|DumpPcode:" "$WORK/ro_import.log" | sed 's/^INFO *//; s/(GhidraScript).*//'
cp "$WORK/raceon.pcode" "$HERE/raceon.pcode"
