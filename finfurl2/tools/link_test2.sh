#!/bin/sh
# two headless linked copies on this PC, from build/: ../tools/link_test2.sh <instructions> [press1] [press2] [shots]  (each copy in lcab1/, lcab2/: S23_CABINET_DIR; BK=file a backup each, FW=1 the link chip log)
N=${1:-20000000000}; P1=${2:-}; P2=${3:-}; SH=${4:-3000,6000}
for c in 1 2; do
  rm -rf lcab$c/shots; mkdir -p lcab$c/shots
  eval P=\$P$c
  ( MSYS2_ENV_CONV_EXCL='*' S23_CABINET_DIR=lcab$c F2_LINK=$c:2:23650 F2_LINK_WAIT=60 F2_FWLOG=${FW:-} F2_TESTID=${TID:-} S23_BACKUP=${BK:-} S23_RAMDUMP=${RD:-} F2_SH2LOG=${SL:-} F2_SH2DUMP=${SD:-1200} S23_PRESS="$P" S23_SHOTLIST=shots:$SH ./finfurl2.exe reset $N > lcab$c/out.txt 2>&1 ) &
done
wait
for c in 1 2; do echo "== cab$c"; grep -a "\[LINK\]" lcab$c/finfurl2.log lcab$c/out.txt | head -8; done
