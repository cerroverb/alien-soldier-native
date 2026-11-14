#!/usr/bin/env python3
"""The vertical blank handler's parts, timed on BlastEm and Genesis Plus GX with the input by
logic pass (as passlags.py), from the handler's entry, each call it makes, to GameFrame's return.
Where the two cores part, this says in which part (the pads, the DMAs, the VDP's registers, the
scroll, the sound, the pause, the random number, the game's logic).

    tools/oracle/segtime.py gpgx|blastem ROM --frames N --script @FILE [--hold ...] [--hold-if ...] --out FILE
    tools/oracle/segtime.py compare GPGX.txt BLASTEM.txt [--from PASS]

A line a frame with one handler in it (a nested one, a lag frame, is left out), the pass, the
frame, then each part's master clocks. --points times other parts (the same with both runs and
compare)."""
import argparse, os, struct, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'hybrid'))
import retro
from retro import Core
from script import Player

# the handler's entry, then the instruction calling each part (each part ends where the next starts)
POINTS = [(0xA7A, 'head'), (0xB32, 'ReadPads'), (0xB36, 'VBlankDma'), (0xB3A, 'VdpWriteRegs'),
          (0xB3E, 'ScrollLayout'), (0xB44, 'between'), (0xB64, 'UpdateSound'), (0xB68, 'CheckPause'),
          (0xB6C, 'Random'), (0xB72, 'GameFrame'), (0xB76, None)]
NAMES = [n for _, n in POINTS if n]
BLASTEM = os.environ.get('BLASTEM', '/home/user/refs/blastem/libblastem.so')


def drive(c, a, each):
    p = Player(a.script)
    holds = [(int(k, 16), int(v, 16)) for k, v in (kv.split('=') for kv in a.hold.split(',') if kv)]
    cond = None
    if a.hold_if:
        w, _, rest = a.hold_if.partition(':'); wa, wv = w.split('='); k, v = rest.split('=')
        cond = (int(wa, 16), int(wv, 16), int(k, 16), int(v, 16))
    for f in range(a.frames):
        n = c.peek_w(0xFFA280) + 1 if f else 0
        p.at(c, n)
        for ad, v in holds: c.poke_w(ad, v)
        if cond and c.peek_w(cond[0]) == cond[1]: c.poke_w(cond[2], cond[3])
        c.run()
        each(f, c.peek_w(0xFFA280))


def parts(hits):
    """a frame's hits [(time, pc)] -> each part's master clocks, or None"""
    hits.sort()
    if sum(1 for _, pc in hits if pc == POINTS[0][0]) != 1:
        return None
    at, k = {}, 0
    for t, pc in hits:
        if k < len(POINTS) and pc == POINTS[k][0]:
            at[pc] = t; k += 1
    if k < len(POINTS):
        return None
    ts = [at[pc] for pc, _ in POINTS]
    return [ts[i + 1] - ts[i] for i in range(len(ts) - 1)]


def run_gpgx(a):
    from oracle import Oracle
    o = Oracle(); o.load(a.rom)
    for pc, _ in POINTS: o.bp(pc)
    seen = {pc: 0 for pc, _ in POINTS}
    out = open(a.out, 'w')

    def each(f, n):
        hits = []
        for pc in seen:
            h = o.hits(pc); k = h - seen[pc]; seen[pc] = h
            if k > 0: hits += [(t, pc) for t in o.bp_times(pc)[-k:]]
        r = parts(hits)
        if r: out.write('%d %d %s\n' % (n, f, ' '.join(map(str, r))))
    drive(o, a, each)


def run_blastem(a):
    J = retro.JOY
    retro.GENESIS.update({'A': J['B'], 'B': J['A'], 'C': J['R'], 'X': J['Y'], 'Y': J['X'], 'Z': J['L']})
    log = tempfile.NamedTemporaryFile(suffix='.hooks', delete=False).name
    os.environ['BLASTEM_HOOKS'] = log + ':' + ','.join('%X' % pc for pc, _ in POINTS)
    c = Core(BLASTEM); c.load(a.rom)
    passes = []
    drive(c, a, lambda f, n: passes.append(n))
    del c
    d = open(log, 'rb').read(); os.unlink(log)
    by = {}
    for i in range(0, len(d) - 11, 12):
        frame, pc, cyc = struct.unpack_from('<3I', d, i)
        by.setdefault(frame, []).append((cyc, pc))
    with open(a.out, 'w') as out:
        for frame in sorted(by):
            r = parts(by[frame])
            if r and 0 < frame <= len(passes):
                out.write('%d %d %s\n' % (passes[frame - 1], frame - 1, ' '.join(map(str, r))))


def compare(a):
    def load(p):
        d = {}
        for l in open(p):
            v = list(map(int, l.split()))
            d.setdefault(v[0], v[2:])
        return d
    g, b = load(a.a), load(a.b)
    both = [n for n in sorted(set(g) & set(b)) if n >= a.start]
    print('passes', len(both))
    print('%-13s %12s %12s %10s %10s' % ('part', 'gpgx mean', 'blastem mean', 'mean diff', 'passes off'))
    for i, name in enumerate(NAMES):
        dg = [g[n][i] for n in both]; db = [b[n][i] for n in both]
        diff = [y - x for x, y in zip(dg, db)]
        off = sum(1 for x in diff if abs(x) > a.tol)
        print('%-13s %12.0f %12.0f %+10.0f %10d' % (name, sum(dg) / len(dg), sum(db) / len(db), sum(diff) / len(diff), off))


ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
ap.add_argument('what'); ap.add_argument('a'); ap.add_argument('b', nargs='?')
ap.add_argument('--frames', type=int); ap.add_argument('--script'); ap.add_argument('--hold', default='')
ap.add_argument('--hold-if', default=''); ap.add_argument('--out')
ap.add_argument('--from', dest='start', type=int, default=0); ap.add_argument('--tol', type=int, default=60)
ap.add_argument('--points', default='', help='other parts: ADDR:NAME,...,ADDR (hex; the first the start, each part to the next point; the last only ends one)')
a = ap.parse_args()
if a.points:
    pts = [x.split(':') for x in a.points.split(',')]
    POINTS[:] = [(int(p[0], 16), p[1] if len(p) > 1 else None) for p in pts]
    POINTS[0] = (POINTS[0][0], POINTS[0][1] or 'start')
    NAMES[:] = [n for _, n in POINTS if n]
if a.what == 'compare': compare(a)
else:
    a.rom = a.a
    (run_gpgx if a.what == 'gpgx' else run_blastem)(a)
