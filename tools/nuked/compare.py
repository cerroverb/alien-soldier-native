#!/usr/bin/env python3
"""compare.py BLASTEM_LOG W1.txt [W2.txt ...], the frame each pass begins on, Nuked-MD against
BlastEm, printed where the difference changes. BLASTEM_LOG lines are "frame pass ..." (one per
frame), W files are chunk.sh's watch logs (mcycles at 2x the master clock). The pass counter
restarts in the demo, so passes are matched within segments split at each restart."""
import sys
FRAME = 2 * 896040  # master clocks x2 per NTSC frame
def segs(rows):
    out, cur, last = [], {}, -1
    for f, p in rows:
        if p < last - 5: out.append(cur); cur = {}
        cur.setdefault(p, f); last = p
    out.append(cur); return out
b = [tuple(map(int, l.split()[:2])) for l in open(sys.argv[1])]
n = []
for w in sys.argv[2:]:
    for l in open(w):
        x = l.split()
        if len(x) == 4 and x[1] == 'FFA280': n.append((int(x[0]) // FRAME, int(x[2], 16)))
for i, (sb, sn) in enumerate(zip(segs(b), segs(n))):
    last = None
    for p in sorted(sn):
        if p in sb and sn[p] - sb[p] != last:
            last = sn[p] - sb[p]
            print('segment', i, 'pass', p, 'nuked', sn[p], 'blastem', sb[p], 'diff', last)
