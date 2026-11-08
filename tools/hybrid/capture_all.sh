#!/usr/bin/env bash
# The capture sessions (tools/hybrid/capture.py) as recipes, each writes out/captures/NAME.cap.
# The input scripts are evidence_all.sh's (it makes them, run it first on a clean checkout).
#   capture_all.sh               every session
#   capture_all.sh NAME...       those sessions
# A session is GROUP_SCENARIO, the routines of a group, recorded over a scenario's play.
# Groups
#   engine     the engine's routines, names.txt's headings for the reset's set-up, the pads,
#              the vertical blank, H-interrupt effects, the VDP, background jobs, arithmetic
#   frame      the vertical-blank interrupt ($A7A, the level 6 vector) and every routine under it
#   boot       the reset ($200, the reset vector) and every routine under it, up to the main loop
#   sound      the 68k's sound driver (the routines from $82324 to $83E6F and from $84A70 to
#              $84C17, the PSG part after the Z80's program)
#   all        every routine of the disassembly
#   HEADING    (any other word) the routines tools/disasm/names.txt lists under a heading
#              "# ---- ..." that contains it ('|' between several)
# Scenarios (evidence_all.sh's), attract (power on, no input), game (a game from the title,
# Start every 600 frames), stageN and rushN (stage N, 0-24, the player's health held).
# Every session keeps a record only when it runs an instruction or a branch direction no kept
# record of its routine ran (--novel, tools/hybrid/capcov.py reports what is still untested),
# GROUP_SCENARIO_spread samples calls across the session instead (--spread).
set -euo pipefail
cd "$(dirname "$0")/../.."
ROM="Alien Soldier (J) [!].bin"
PY="python3"
CAP="$PY tools/hybrid/capture.py"
mkdir -p out/captures
HOLD="FFA216=0200"
NSTAGES=${NSTAGES:-25}

# the routines under the given ones, leaf first (tools/disasm/draft.py --tree)
tree() { $PY tools/disasm/draft.py --tree "$1" --names; }
# the routines whose entry is in [lo, hi) (build/disasm/routines.json)
range() {
  $PY - "$1" "$2" <<'PYEOF'
import json, sys
lo, hi = int(sys.argv[1], 16), int(sys.argv[2], 16)
rt = json.load(open('build/disasm/routines.json'))
print(','.join(n for n, r in sorted(rt.items(), key=lambda kv: kv[1]['addr']) if lo <= r['addr'] < hi))
PYEOF
}
# the routines tools/disasm/names.txt lists under a heading "# ---- ..." that contains $1
names() {
  $PY - "$1" <<'PYEOF'
import sys
out, on = [], False
for line in open('tools/disasm/names.txt'):
    if line.startswith('# ----'):
        on = any(w in line for w in sys.argv[1].split('|'))
        continue
    w = line.split('#', 1)[0].split()
    if on and len(w) >= 2 and int(w[0], 16) < 0xFF0000 and not w[1].startswith('.'):   # '.': inner
        out.append(w[1])
print(','.join(out))
PYEOF
}
group() {
  case $1 in
    engine) names "the reset's set-up|the pads|the vertical blank|H-interrupt effects|the VDP|background jobs|arithmetic|the sound, the 68k" ;;
    frame) tree 000A7A ;;
    boot)  tree 000200 ;;
    sound) echo "$(range 082324 083E70),$(range 084A70 084C18)" ;;
    all)   range 000000 200000 ;;
    *)     names "$1" ;;
  esac
}

stage_poke() {   # the pokes that pick stage $1 while the setup screens run
  $PY -c "print(';'.join(f'{f}:FFA204={2 * $1:04X}' for f in range(1450, 1560)))"
}
scenario() {     # capture.py's arguments for a scenario
  case $1 in
    attract) echo "--frames 30000" ;;
    game)    echo "--frames 60000 --script @out/scripts/game.txt" ;;
    stage*)  n=${1#stage}; echo "--frames 30000 --script @out/scripts/stage$n.txt --hold $HOLD --poke $(stage_poke "$n")" ;;
    rush*)   n=${1#rush}; echo "--frames 60000 --script @out/scripts/rush$n.txt --hold $HOLD --poke $(stage_poke "$n")" ;;
    *) echo "no scenario $1" >&2; exit 1 ;;
  esac
}

session() {
  local name=$1; shift
  echo "== $name"
  $CAP "$ROM" --out "out/captures/$name.cap" "$@" | tail -3
}

run() {
  local s=$1 g sc fns mode=(--max 64 --novel)
  case $s in *_spread) s=${s%_spread}; mode=(--max 16 --spread) ;; esac
  g=${s%%_*}; sc=${s#*_}
  fns=$(group "$g")
  [ -n "$fns" ] || { echo "== $1: no routines in group $g"; return; }
  # shellcheck disable=SC2046
  session "$1" --fn "$fns" "${mode[@]}" $(scenario "$sc")
}

SCEN="attract game"
for n in $(seq 0 $((NSTAGES - 1))); do SCEN="$SCEN stage$n"; done
ALL=""
for g in engine; do
  for s in $SCEN; do ALL="$ALL ${g}_$s"; done
done
ALL="$ALL engine_attract_spread engine_game_spread"
for s in ${@:-$ALL}; do run "$s"; done
