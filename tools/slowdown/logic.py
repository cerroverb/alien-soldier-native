#!/usr/bin/env python3
"""The game's logic with the slowdown off, every golden run, 4 at a time, a build's RAM by frame,
to show that a change of charges changed no logic.
usage, logic.py BIN OUTDIR       (writes OUTDIR/NAME.golden)
       logic.py cmp DIR_A DIR_B  (prints 'logic, N of 28 runs differ', 0 is the pass)
A run killed early prints a return code of -15, which is not a change of logic."""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import golden as g  # noqa, E402
INP = os.path.join(ROOT, 'out', 'golden', 'inputs')
if sys.argv[1] == 'cmp':
    a, b = sys.argv[2], sys.argv[3]
    bad = 0
    for name, frames, _ in g.RUNS:
        x = g.lines(os.path.join(a, name + '.golden')); y = g.lines(os.path.join(b, name + '.golden'))
        d = next((p[0] for p, q in zip(x, y) if p[1] != q[1]), None)
        if d is None and len(x) != len(y): d = 'len %d/%d' % (len(x), len(y))
        print(name, 'RAM same' if d is None else 'RAM differs at frame %s' % d); bad += d is not None
    print('logic: %d of %d runs differ' % (bad, len(g.RUNS))); sys.exit(0)
game = os.path.abspath(sys.argv[1]); out = os.path.abspath(sys.argv[2]); os.makedirs(out, exist_ok=True)
def run(r):
    name, frames, opts = r
    args = [game, '--slowdown', 'off', '--frames', str(frames), '--golden', os.path.join(out, name + '.golden')]
    for k, o in enumerate(opts):
        args.append(os.path.join(INP, o) if k and opts[k - 1] == '--input' else o)
    p = subprocess.run(args, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    return name, p.returncode
with ThreadPoolExecutor(4) as ex:
    for n, rc in ex.map(run, sorted(g.RUNS, key=lambda r: -r[1])): print(n, rc)
