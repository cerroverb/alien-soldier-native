#!/bin/sh
# The native game's attract demo with --slowdown on (Start at frame 700, as BlastEm's run gets it
# at pass 606, tools/oracle/logictime.py blastem ROM --frames 7000 --script
# @tools/slowdown/demo_by_pass.txt), its passes in logictime.py's format (the pass, its frame,
# GameFrame's master clocks, the handler's entry to GameFrame's return, the bank accesses).
# --input-by-pass is not used, the demo restarts the pass counter and would get Start again.
#   tools/slowdown/native_demo.sh BIN ROM OUT [FRAMES]
set -e
HERE=$(dirname "$0")
M=$(mktemp --suffix=.marks)
ALIENSOLDIER_MARKS=$M "$1" --headless --slowdown on --frames "${4:-7000}" --rom "$2" --input "$HERE/demo_by_frame.txt" >/dev/null 2>&1
python3 - "$M" "$3" <<'PY'
import sys
out = open(sys.argv[2], 'w'); v = g = None
for l in open(sys.argv[1]):
    n, f, pc, t, k = l.split()[:5]; n, f, t, k = int(n), int(f), int(t), int(k); pc = int(pc, 16)
    if pc == 0xA7A: v, g = (f, t), None
    elif pc == 0xC16: g = (n, f, t, k)
    elif pc == 0xB76 and g and g[1] == f:
        out.write('%d %d %d %d %d\n' % (g[0], f, t - g[2], t - v[1] if v and v[0] == f else -1, k - g[3])); g = None
PY
rm -f "$M"
