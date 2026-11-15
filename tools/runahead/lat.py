#!/usr/bin/env python3
"""Input lag per button, from a state in play, a press at frame P (held H frames) against no press,
the first frame whose shown picture differs. Lag = that frame - (P + 1), 0 when the picture shown
at the first handshake after the pad was read already changes.
usage, tools/runahead/lat.py BIN STATE FIRST [extra args...]
(a state in play, aliensoldier --headless --input out/scripts/stage3.txt --hold FFA216=0200
 --hold-if FFA284=0074:FFA204=0006 --frames 1700 --save-state 1690:FILE, FIRST 1760)"""
import os, subprocess, sys
BIN, STATE, P = sys.argv[1], sys.argv[2], int(sys.argv[3])
extra = sys.argv[4:]
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
D = os.path.join(ROOT, 'out', 'runahead', 'lat')
os.makedirs(D, exist_ok=True)
H, END = 20, P + 40
def run(tag, script):
    sp = os.path.join(D, tag + '.txt'); gp = os.path.join(D, tag + '.golden')
    open(sp, 'w').write(script)
    subprocess.run([BIN, '--headless', '--load-state', STATE, '--input', sp, '--frames', str(END), '--golden', gp] + extra,
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    pics = {}
    for l in open(gp):
        f = l.split()
        pics[int(f[0])] = f[4]
    return pics
base = run('none', '0:\n')
for b in ['RIGHT', 'LEFT', 'UP', 'DOWN', 'A', 'B', 'C', 'START']:
    p = run(b, '0:\n%d:%s\n%d:\n' % (P, b, P + H))
    diff = [f for f in sorted(p) if f > P and p[f] != base.get(f)]
    print('%-6s %s' % (b, ('lag %d (first changed picture at frame %d)' % (diff[0] - (P + 1), diff[0])) if diff else 'no change'))
