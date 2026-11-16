#!/bin/sh
# chunk.sh N, Nuked-MD (594ca2a with nuked-md.patch, built in $NMD/build) from chunk N-1's state
# (power on for 1) for $SECS seconds of host time, its state saved as $OUT/cN.sav, the bus writes to
# $FFA280 (pass counter), $FFA284 and $FFA204 in $OUT/wN.txt. Start is pressed at pass 606 in chunk 1
# only, the demo restarts the pass counter, so a later chunk would press it again.
# NMD, the Nuked-MD checkout. ROM, the cartridge. OUT, where saves and logs go (never committed).
N=$1; P=$((N - 1))
: "${NMD:?set NMD}" "${ROM:?set ROM}" "${OUT:?set OUT}" "${SECS:=6900}"
mkdir -p "$OUT"
cd "$NMD/build" || exit 1
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy NMD_WATCH=FFA280,FFA284,FFA204
[ "$N" -eq 1 ] && export NMD_INPUT="606:START,610:"
[ "$N" -gt 1 ] && export NMD_LOAD="$OUT/c$P.sav"
NMD_SECONDS=$SECS NMD_SAVE="$OUT/c$N.sav" NMD_WATCH_OUT="$OUT/w$N.txt" ./Nuked-MD -jap -v /dev/null -a /dev/null "$ROM" 2>&1 | grep -v "^frame" > "$OUT/log$N.txt"
echo "chunk $N done" >> "$OUT/log$N.txt"
