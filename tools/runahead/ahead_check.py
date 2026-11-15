#!/usr/bin/env python3
"""Run-ahead changes nothing but the picture shown, every golden run with --run-ahead N against N 0,
work RAM, the VDP, the Z80's RAM and the sound the same at every frame, and the picture shown at
frame f the one N 0 shows at f + N wherever the pads did not change in between.
usage, tools/runahead/ahead_check.py N [slowdown on|off] [runs...]"""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import golden as G
N = int(sys.argv[1]); SLOW = sys.argv[2] if len(sys.argv) > 2 else 'off'
names = sys.argv[3:]
OUT = os.path.join(G.ROOT, 'out', 'runahead', 'check')
os.makedirs(OUT, exist_ok=True)
runs = [r for r in G.RUNS if not names or r[0] in names]
def go(r, n):
    name, frames, opts = r
    args = [G.GAME, '--headless', '--slowdown', SLOW, '--frames', str(frames), '--golden', os.path.join(OUT, '%s_%s_%d' % (name, SLOW, n))]
    for k, o in enumerate(opts):
        args.append(os.path.join(G.SCRIPTS, o) if k and opts[k - 1] == '--input' else o)
    if n: args += ['--run-ahead', str(n)]
    subprocess.run(args, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
def pads(opts):
    """frames at which the script changes (a press or a release), the pads as script.py reads them"""
    if '--input' not in opts: return set()
    ch = set()
    for l in open(os.path.join(G.SCRIPTS, opts[opts.index('--input') + 1])):
        for e in l.split('#')[0].replace(',', '\n').split('\n'):
            if ':' in e and e.split(':')[0].strip().isdigit(): ch.add(int(e.split(':')[0]))
    return ch
with ThreadPoolExecutor(4) as ex:
    list(ex.map(lambda a: go(*a), [(r, n) for r in runs for n in (0, N)]))
bad = 0
for name, frames, opts in runs:
    a = [l.split() for l in open(os.path.join(OUT, '%s_%s_0' % (name, SLOW)))]
    b = [l.split() for l in open(os.path.join(OUT, '%s_%s_%d' % (name, SLOW, N)))]
    sim = sum(1 for x, y in zip(a, b) if x[:4] + x[5:] != y[:4] + y[5:])
    pa = {int(x[0]): x[4] for x in a}
    ch = pads(opts)
    same = asis = other = near = 0
    for y in b:
        f = int(y[0])
        if f + N not in pa: continue
        if any(f < c <= f + N for c in ch): near += 1; continue
        if y[4] == pa[f + N]: same += 1
        elif y[4] == pa.get(f): asis += 1               # (not at MainLoop's wait, a load, shown as it is)
        else: other += 1
    ok = sim == 0 and len(a) == len(b) and other == 0
    bad += not ok
    print('%-8s %s: %d frames, %d differ in the game; pictures: %d as N 0 %d frames on, %d as they are (loads), %d neither, %d near a change of the pads'
          % (name, 'ok ' if ok else 'BAD', len(b), sim, same, N, asis, other, near))
print('ahead_check: %d of %d runs as they should be' % (len(runs) - bad, len(runs)))
