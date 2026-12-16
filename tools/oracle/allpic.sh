#!/bin/bash
# usage, allpic.sh OUTDIR     piccmp.py on every golden run's input (4 at a time), OUTDIR/summary.txt
#                             gets each run's 'same' line and 'done' at the end. Compare two
#                             builds' summaries sorted, no difference is the pass.
. "$(dirname "$0")/../slowdown/common.sh"
O=$(realpath -m "$1"); mkdir -p "$O"; : > "$O/summary.txt"; : > "$WORK/empty.txt"
one() {
  n=$1; f=$2; sc=$3; shift 3
  rm -rf "$O/$n"; python3 tools/oracle/piccmp.py "$ROM" $sc $f "$O/$n" "$@" > "$O/$n.log" 2>&1
  echo "$n $(grep '^same' "$O/$n.log")" >> "$O/summary.txt"
}
run() { while [ $(jobs -r | wc -l) -ge 4 ]; do sleep 5; done; one "$@" & }
run attract 7500 "$WORK/empty.txt"
run game 12000 out/scripts/game.txt
for n in $(seq 0 24); do run stage$n 12000 out/scripts/stage$n.txt $(hold $n); done
run rush0 30000 out/scripts/rush0.txt $(hold 0)
wait
echo done >> "$O/summary.txt"
