#!/usr/bin/env python3
"""Each logic pass's time on BlastEm or Genesis Plus GX, the input by pass (as passlags.py), for
finding where the two cores' frames part, GameFrame's entry ($000C16) to its return into the
vertical blank's handler ($000B76), and the handler's entry ($000A7A), in master clocks.

    tools/oracle/logictime.py gpgx|blastem ROM --frames N --script @FILE [--hold ...] [--hold-if ...] --out FILE
    tools/oracle/logictime.py compare GPGX.txt BLASTEM.txt [--from PASS]

GPGX, the oracle (build/oracle.so, make oracle) and its breakpoint times. BlastEm, its libretro
core patched by tools/patches/blastem-hooks.sh (BLASTEM, default /home/user/refs/blastem/libblastem.so),
its hooks' log. The output, a line a pass, the pass, the frame it ran in, GameFrame's master
clocks, the handler's entry to GameFrame's return."""
import argparse, ctypes as C, os, struct, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'hybrid'))
import retro
from retro import Core
from script import Player

VBLANK, GAMEFRAME, BACK = 0xA7A, 0xC16, 0xB76
BLASTEM = os.environ.get('BLASTEM', '/home/user/refs/blastem/libblastem.so')


def holds_of(a):
    holds = [(int(k, 16), int(v, 16)) for k, v in (kv.split('=') for kv in a.hold.split(',') if kv)]
    cond = None
    if a.hold_if:
        w, _, rest = a.hold_if.partition(':'); wa, wv = w.split('='); k, v = rest.split('=')
        cond = (int(wa, 16), int(wv, 16), int(k, 16), int(v, 16))
    return holds, cond


def drive(c, a, each):
    """the frames, the input by pass, each(frame, pass) after every frame"""
    p = Player(a.script)
    holds, cond = holds_of(a)
    for f in range(a.frames):
        n = c.peek_w(0xFFA280) + 1 if f else 0
        p.at(c, n)
        for ad, v in holds: c.poke_w(ad, v)
        if cond and c.peek_w(cond[0]) == cond[1]: c.poke_w(cond[2], cond[3])
        c.run()
        each(f, c.peek_w(0xFFA280))


def run_gpgx(a):
    from oracle import Oracle
    o = Oracle()
    o.load(a.rom)
    for pc in (VBLANK, GAMEFRAME, BACK): o.bp(pc)
    out = open(a.out, 'w')
    seen = {pc: 0 for pc in (VBLANK, GAMEFRAME, BACK)}

    def each(f, n):
        new = {}
        for pc in seen:
            hits = o.hits(pc)
            times = o.bp_times(pc)
            k = hits - seen[pc]
            new[pc] = times[-k:] if k > 0 else []
            seen[pc] = hits
        for g, b in zip(new[GAMEFRAME], new[BACK]):
            v = [t for t in new[VBLANK] if t <= g]
            out.write('%d %d %d %d\n' % (n, f, b - g, (b - v[-1]) if v else -1))
    drive(o, a, each)


def run_blastem(a):
    J = retro.JOY
    retro.GENESIS.update({'A': J['B'], 'B': J['A'], 'C': J['R'], 'X': J['Y'], 'Y': J['X'], 'Z': J['L']})
    log = tempfile.NamedTemporaryFile(suffix='.hooks', delete=False).name
    os.environ['BLASTEM_HOOKS'] = '%s:%X,%X,%X' % (log, VBLANK, GAMEFRAME, BACK)
    c = Core(BLASTEM)
    c.load(a.rom)
    frames = []
    drive(c, a, lambda f, n: frames.append(n))
    del c
    d = open(log, 'rb').read()
    hits = [struct.unpack_from('<3I', d, i) for i in range(0, len(d) - 11, 12)]
    out = open(a.out, 'w')
    last_v, g = None, None
    for frame, pc, cyc in hits:                     # (BlastEm's count is rebased each frame, hits within one)
        if pc == VBLANK: last_v = (frame, cyc)
        elif pc == GAMEFRAME: g = (frame, cyc)
        elif pc == BACK and g and g[0] == frame:
            n = frames[frame - 1] if 0 < frame <= len(frames) else -1
            out.write('%d %d %d %d\n' % (n, frame - 1, cyc - g[1], (cyc - last_v[1]) if last_v and last_v[0] == frame else -1))
            g = None
    os.unlink(log)


def compare(a):
    def load(p):
        d = {}
        for l in open(p):
            n, f, gf, tot = map(int, l.split())
            d.setdefault(n, (f, gf, tot))
        return d
    g, b = load(a.a), load(a.b)
    rows = [(n, g[n], b[n]) for n in sorted(set(g) & set(b)) if n >= a.start]
    print('passes', len(rows))
    big = [(n, x, y) for n, x, y in rows if abs(y[1] - x[1]) > a.tol]
    print('GameFrame differs by more than %d master clocks in %d passes' % (a.tol, len(big)))
    for n, x, y in big[:a.show]:
        print('  pass %d: gpgx frame %d %d (from the handler %d), blastem frame %d %d (%d): %+d' %
              (n, x[0], x[1], x[2], y[0], y[1], y[2], y[1] - x[1]))


ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
ap.add_argument('what')
ap.add_argument('a'); ap.add_argument('b', nargs='?')
ap.add_argument('--frames', type=int); ap.add_argument('--script'); ap.add_argument('--hold', default='')
ap.add_argument('--hold-if', default=''); ap.add_argument('--out')
ap.add_argument('--from', dest='start', type=int, default=0); ap.add_argument('--tol', type=int, default=200)
ap.add_argument('--show', type=int, default=20)
a = ap.parse_args()
if a.what == 'compare': compare(a)
else:
    a.rom = a.a
    (run_gpgx if a.what == 'gpgx' else run_blastem)(a)
