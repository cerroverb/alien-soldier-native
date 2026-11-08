#!/usr/bin/env bash
# The disassembly's evidence from nothing, the input scripts of every session, then each session
# through the oracle into out/evidence (tools/hybrid/evidence.py), then the summary.
#   attract     power on, no input, the logos, the story, the title, its demos
#   game        a game from the title (Start ten times a second apart from frame 900, the title,
#               the weapon setup's four slots and pages, the control test), then random play on
#               pad 1 from frame 1700, Start every 600 frames (pauses, the game over, continues)
#   stageN      stages 0-24 (StageTableIndex $FFA204, the stage times 2, written over frames
#               1450-1559, while the setup screens run), the player's health held at $200
#               ($FFA216), random play, Start every 5000 frames
#   rushN       as stageN for 60,000 frames, alternating 1,500 frames of random play with 1,500
#               of running right, firing and jumping
# Needs build/oracle.so (make oracle).
# EVIDENCE=DIR writes there instead of out/evidence (to compare a rebuild with the last).
set -euo pipefail
cd "$(dirname "$0")/../.."
ROM="Alien Soldier (J) [!].bin"
PY="python3"
FRAMES=${FRAMES:-30000}
EV=${EVIDENCE:-out/evidence}
NSTAGES=${NSTAGES:-25}
mkdir -p out/scripts
menu=""
for k in $(seq 0 9); do f=$((900 + k * 60)); menu="$menu$f:START,$((f + 4)):,"; done
menu="${menu%,}"
$PY tools/oracle/randscript.py out/scripts/game.txt --seed 100 --frames 60000 --pads 1 \
    --insert "0:,$menu" --from 1700 --start-every 600 > /dev/null
stage_poke() {   # the pokes that pick stage $1 while the setup screens run
  $PY -c "print(';'.join(f'{f}:FFA204={2 * $1:04X}' for f in range(1450, 1560)))"
}
HOLD="FFA216=0200"
rm -rf "$EV"
$PY tools/hybrid/evidence.py "$ROM" --out "$EV" --name attract --frames 30000 > /dev/null
$PY tools/hybrid/evidence.py "$ROM" --out "$EV" --name game --frames 60000 --script @out/scripts/game.txt > /dev/null
for n in $(seq 0 $((NSTAGES - 1))); do
  $PY tools/oracle/randscript.py out/scripts/stage$n.txt --seed $((200 + n)) --frames "$FRAMES" --pads 1 \
      --insert "0:,$menu" --from 1700 --start-every 5000 > /dev/null
  $PY tools/hybrid/evidence.py "$ROM" --out "$EV" --name stage$n --frames "$FRAMES" --script @out/scripts/stage$n.txt \
      --hold "$HOLD" --poke "$(stage_poke $n)" > /dev/null
done
for n in $(seq 0 $((NSTAGES - 1))); do
  $PY tools/oracle/randscript.py out/scripts/rush$n.txt --seed $((500 + n)) --frames 60000 --pads 1 \
      --insert "0:,$menu" --from 1700 --start-every 5000 --rush 1500 > /dev/null
  $PY tools/hybrid/evidence.py "$ROM" --out "$EV" --name rush$n --frames 60000 --script @out/scripts/rush$n.txt \
      --hold "$HOLD" --poke "$(stage_poke $n)" > /dev/null
done
$PY tools/hybrid/evidence.py "$ROM" --out "$EV" --summary
