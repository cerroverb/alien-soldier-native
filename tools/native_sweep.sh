#!/usr/bin/env bash
# The native game through every stage, headless, the evidence runs' inputs (evidence_all.sh makes
# them, game, a game from the title with Start every 600 frames, stageN, 30,000 frames of random
# play, rushN, 60,000 alternating random play with running right and firing), the player's health
# held, stage N picked by holding the stage index ($FFA204, 2 N) while the weapon setup is up (mode
# $74, the native setup comes up at another frame than the oracle's, so a poke by frame misses).
# A run passes when it plays its frames out, a routine not ported, a crash or a hang (past its
# time limit) fails it. Each run's log (the mode and stage every 30 frames) goes to
# out/sweep/NAME.log, and a summary is printed, the stages and modes each run went through.
#   tools/native_sweep.sh [NAME...]     (default, attract game stage0-24 rush0-24, JOBS=3 at once)
set -uo pipefail
cd "$(dirname "$0")/.."
BIN=${BIN:-build/aliensoldier}
HOLD="FFA216=0200"
JOBS=${JOBS:-3}
mkdir -p out/sweep
[ -x "$BIN" ] || { echo "no $BIN (make aliensoldier)"; exit 1; }

one() {
  local name=$1 frames=30000 script="" pick=""
  case $name in
    attract) frames=30000 ;;
    game) frames=60000; script=out/scripts/game.txt ;;
    stage*) script=out/scripts/$name.txt; pick=$(printf 'FFA284=0074:FFA204=%04X' $((2 * ${name#stage}))) ;;
    rush*) frames=60000; script=out/scripts/$name.txt; pick=$(printf 'FFA284=0074:FFA204=%04X' $((2 * ${name#rush}))) ;;
    *) echo "$name: no such run"; return 1 ;;
  esac
  [ -z "$script" ] || [ -f "$script" ] || { echo "$name: no $script (tools/hybrid/evidence_all.sh)"; return 1; }
  ALIENSOLDIER_TRACE=1 timeout --signal=KILL $((frames / 60 + 600)) "$BIN" --headless --slowdown "${SLOWDOWN:-on}" --frames "$frames" \
      ${script:+--input "$script"} ${script:+--hold "$HOLD"} ${pick:+--hold-if "$pick"} > "out/sweep/$name.out" 2> "out/sweep/$name.log"
  echo "$?" > "out/sweep/$name.status"
}
export -f one
export BIN HOLD

ALL="attract game"
for n in $(seq 0 24); do ALL="$ALL stage$n"; done
for n in $(seq 0 24); do ALL="$ALL rush$n"; done
RUNS=${*:-$ALL}
printf '%s\n' $RUNS | xargs -P "$JOBS" -I{} bash -c 'one {}'
fail=0
for name in $RUNS; do
  st=$(cat "out/sweep/$name.status" 2>/dev/null || echo none)
  modes=$(grep -o 'mode [0-9A-F]*' "out/sweep/$name.log" | awk '{print $2}' | uniq | paste -sd' ')
  stages=$(grep -o 'stage [0-9A-F]*' "out/sweep/$name.log" | awk '{print $2}' | sort -u | paste -sd' ')
  last=$(grep -o '^frame [0-9]*' "out/sweep/$name.log" | tail -1)
  bad=$(grep -m1 'not ported' "out/sweep/$name.log")
  want=$(grep -o '^[0-9]* frames' "out/sweep/$name.out" | tail -1)
  if [ "$st" = 0 ] && [ -z "$bad" ]; then echo "ok   $name: $want; stages $stages; modes $modes"
  else fail=1; echo "FAIL $name (status $st): $last; ${bad:-crashed or hung}; stages $stages"; fi
done
exit $fail
