#!/usr/bin/env python3
"""Two routinetime.py outputs (BlastEm's, the native's) by consecutive pairs of marks in the same
pass, each pair's count on both and its mean time in 68000 cycles (master clocks / 7), the pairs
sorted by count times the difference. A pair long on one side and the next short by the same is
a charge in the wrong place (most often a routine charged after the calls it makes), a pair
about 1.5% long on BlastEm is the refresh, which the native adds at its syncs.
usage, pairgap.py BLASTEM_FILE NATIVE_FILE [ROWS]"""
import collections, sys
def pg(f):
    s = collections.defaultdict(lambda: [0, 0]); pp = None
    for l in open(f):
        p = l.split(); ps = p[0]; a = p[2]; t = int(p[3])
        if len(a) > 6: continue          # the native's exit marks
        if pp and pp[0] == ps:
            k = pp[1] + '->' + a; s[k][0] += 1; s[k][1] += t - pp[2]
        pp = (ps, a, t)
    return s
b = pg(sys.argv[1]); n = pg(sys.argv[2])
rows = []
for k in b:
    if k in n and b[k][0] > 50:
        mb = b[k][1] / b[k][0] / 7; mn = n[k][1] / n[k][0] / 7
        rows.append((abs(mn - mb) * b[k][0], k, b[k][0], n[k][0], round(mb, 1), round(mn, 1)))
print('pair count_blastem count_native mean_blastem mean_native')
for r in sorted(rows, reverse=True)[:int(sys.argv[3]) if len(sys.argv) > 3 else 30]: print(*r[1:])
