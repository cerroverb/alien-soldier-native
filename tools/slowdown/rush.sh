#!/bin/bash
# usage, rush.sh blastem STAGE...        BlastEm's marks of tools/slowdown/rush_points.txt, 12000
#                                        frames of out/scripts/stageN.txt (WORK/L{N}_b.txt, slow)
#        rush.sh TAG BIN STAGE...        the same on a native build (WORK/Lm_TAG_N.txt), then
#                                        lags.py against BlastEm's
. "$(dirname "$0")/common.sh"
P=$(cat tools/slowdown/rush_points.txt)
if [ "$1" = blastem ]; then
  shift
  for n in "$@"; do
    python3 tools/slowdown/routinetime.py blastem "$ROM" --frames 12000 --script out/scripts/stage$n.txt $(hold $n) --points "$P" --out "$WORK/L${n}_b.txt" > /dev/null 2>&1
  done
  exit
fi
tag=$1; bin=$2; shift 2
for n in "$@"; do
  BIN=$bin python3 tools/slowdown/routinetime.py native "$ROM" --frames 12000 --script out/scripts/stage$n.txt $(hold $n) --points "$P" --out "$WORK/Lm_${tag}_$n.txt" > /dev/null 2>&1
  python3 tools/slowdown/lags.py "$WORK/L${n}_b.txt" "$WORK/Lm_${tag}_$n.txt"
done
