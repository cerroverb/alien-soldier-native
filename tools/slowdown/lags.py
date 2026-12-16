#!/usr/bin/env python3
"""Lag passes (a pass that took more than one frame) of a BlastEm routinetime.py output against
native ones, the counts, and the passes only one side lags on (the first few of each).
usage, lags.py BLASTEM_FILE NATIVE_FILE..."""
import sys
def lags(f):
    g = {}
    for l in open(f):
        p = l.split()
        if len(p) < 4 or not p[0].isdigit(): continue
        v, fr = int(p[0]), int(p[1])
        if v not in g: g[v] = fr
    vs = sorted(g)
    return {v for a, v in zip(vs, vs[1:]) if g[v] - g[a] > 1}
b = lags(sys.argv[1])
for f in sys.argv[2:]:
    n = lags(f)
    print(f.split('/')[-1], 'blastem', len(b), 'native', len(n), 'only blastem', len(b - n), sorted(b - n)[:6],
          'only native', len(n - b), sorted(n - b)[:6])
