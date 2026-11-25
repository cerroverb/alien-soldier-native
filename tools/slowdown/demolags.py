#!/usr/bin/env python3
"""The attract demo's lag passes (passes 1000-4107) from logictime.py-format runs (BlastEm's, or
native_demo.sh's), with two runs, the passes where they
differ, and GameFrame's length against each other (median and 90th percentile of the difference).

    tools/slowdown/demolags.py BLASTEM.txt NATIVE.txt"""
import statistics, sys


def demo(p):
    rows = [list(map(int, l.split()[:4])) for l in open(p)]
    seg, cur = [], []
    for r in rows:
        if cur and r[0] < cur[-1][0]: seg.append(cur); cur = []
        if cur and r[0] == cur[-1][0]: continue
        cur.append(r)
    seg.append(cur)
    return max(seg, key=len)


def lags(s):
    return [a[0] + 1 for a, b in zip(s, s[1:]) if b[1] - a[1] > 1 and 1000 <= a[0] + 1 <= 4107]


runs = [demo(p) for p in sys.argv[1:]]
for p, s in zip(sys.argv[1:], runs):
    l = lags(s)
    print(p, len(l), ' '.join(map(str, l)))
if len(runs) == 2:
    print('differ', ' '.join(map(str, sorted(set(lags(runs[0])) ^ set(lags(runs[1]))))))
    a, b = {r[0]: r for r in runs[0]}, {r[0]: r for r in runs[1]}
    d = [b[k][2] - a[k][2] for k in a if k in b and 1000 <= k <= 3470]
    if d:
        ad = sorted(map(abs, d))
        print('GameFrame second-first, passes 1000-3470: %d passes, median %d, median |d| %d, 90th percentile |d| %d'
              % (len(d), statistics.median(d), statistics.median(ad), ad[int(len(ad) * .9)]))
