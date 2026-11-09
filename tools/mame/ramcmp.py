#!/usr/bin/env python3
"""Work RAM of two runs frame by frame, a directory of the native game's dumps
(ALIENSOLDIER_RAMDUMP=DIR, at each vertical blank's entry) against a directory of MAME's
(tools/mame/run.py --ramdir DIR --ramlast N, at each frame's end), at a frame offset (MAME's 68k
leaves reset about two frames before the oracle's and the native's). Prints, for each offset, how
many frames are identical and the first that is not, with its differing bytes named, the 68k's
stack ($FE00-$FEFF), the decoders' buffers and v_consoleVersion (MAME's console says $21, the
oracle's $20) are left out.

usage, ramcmp.py NATIVE_DIR MAME_DIR FIRST LAST [OFFSET ...]      (offsets default -3..3)
"""
import os, sys
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
names = {}
for l in open(os.path.join(ROOT, 'src', 'symbols_gen.h')):
    l = l.strip()
    if l.startswith('{ 0x') and 'u, "v_' in l:
        names[int(l[4:8], 16)] = l.split('"')[1]


def nm(a):
    for k in range(a, a - 0x600, -1):
        if k in names:
            return names[k] + ('' if a == k else '+%X' % (a - k))
    return '%04X' % a


def load(p):
    return np.frombuffer(open(p, 'rb').read(), dtype=np.uint8)


def main():
    nat, mame, lo, hi = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
    offsets = [int(x) for x in sys.argv[5:]] or list(range(-3, 4))
    for off in offsets:
        same = tot = 0
        first = None
        for f in range(lo, hi + 1):
            pn, pm = '%s/%06d.ram' % (nat, f), '%s/%06d.ram' % (mame, f + off)
            if not (os.path.exists(pn) and os.path.exists(pm)):
                continue
            a, b = load(pn), load(pm)
            d = a != b
            d[0xFE00:0xFF00] = False
            d[0xB400:0xB480] = False
            d[0xF730:0xF734] = False
            d[0xFF26] = False
            tot += 1
            idx = np.nonzero(d)[0]
            if len(idx) == 0:
                same += 1
            elif first is None:
                first = (f, idx)
        line = 'offset %+d: %d of %d frames identical' % (off, same, tot)
        if first:
            f, idx = first
            line += '; the first not, native frame %d: %d bytes: %s' % (f, len(idx), ' '.join(nm(i) for i in idx[:10]))
        print(line)


if __name__ == '__main__':
    main()
