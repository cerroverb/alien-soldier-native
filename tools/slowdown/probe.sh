#!/bin/bash
# usage, probe.sh STAGE BIN POINTS     BlastEm and a native build on the same marks (hex addresses,
#                                      comma-separated), 12000 frames of out/scripts/stageN.txt,
#                                      then pairgap.py (WORK/p{N}_b.txt, WORK/p{N}_n.txt).
# BlastEm drops the points its JIT cannot stop at (routinetime.py prints the ones it kept), so a
# routine missing from its output was not probed. Which routines run in a stage, a native run
# with ALIENSOLDIER_MARKS=FILE ALIENSOLDIER_MARK_FNS=ADDR, or gdb on the build.
. "$(dirname "$0")/common.sh"
n=$1; bin=$2; P=$3
H="--frames 12000 --script out/scripts/stage$n.txt $(hold $n)"
python3 tools/slowdown/routinetime.py blastem "$ROM" $H --points "$P" --out "$WORK/p${n}_b.txt" > /dev/null 2>&1 &
BIN=$bin python3 tools/slowdown/routinetime.py native "$ROM" $H --points "$P" --out "$WORK/p${n}_n.txt" > /dev/null 2>&1
wait
python3 tools/slowdown/pairgap.py "$WORK/p${n}_b.txt" "$WORK/p${n}_n.txt" 30
