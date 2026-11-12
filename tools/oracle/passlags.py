#!/usr/bin/env python3
"""Lag frames on a libretro core, comparable between emulators, the script's input is given by
logic pass (v_vblankCount, $FFA280, which GameFrame counts), not by frame, so two cores whose
frames fall differently (BlastEm's 68k leaves reset a frame before Genesis Plus GX's) play the
same game, a frame where the count does not move is one whose logic did not run.

    tools/oracle/passlags.py run CORE ROM --frames N --script @FILE [--hold A=V,...]
                             [--hold-if WA=WV:A=V] [--poke F:A=V,...;...] --out FILE
    tools/oracle/passlags.py compare A.txt B.txt

CORE is gpgx (ref/gpgx's libretro core) or blastem (BLASTEM, default
/home/user/refs/blastem/libblastem.so), or a path. The output has a line a frame, the frame, the
pass count, v_mode, v_stage, v_score, v_playerX. compare checks the two runs played the same game
(the state at each pass) and prints both lag lists.

BlastEm's libretro core maps the retropad otherwise than Genesis Plus GX's, B is A, A is B, R is
C, Y is X, X is Y, L is Z (libblastem.c). Both keep work RAM byte-swapped within words."""
import argparse, ctypes as C, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import retro
from retro import Core, RETRO_MEMORY_SYSTEM_RAM
from script import Player

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CORES = {'gpgx': os.path.join(ROOT, 'ref/gpgx/genesis_plus_gx_libretro.so'),
         'blastem': os.environ.get('BLASTEM', '/home/user/refs/blastem/libblastem.so')}
WORDS = (0xA280, 0xA284, 0xA204, 0xA212, 0xA214, 0x8248)   # v_vblankCount v_mode v_stage v_score(2) v_playerX


def run(a):
    so = CORES.get(a.core, a.core)
    if 'blastem' in os.path.basename(so):
        J = retro.JOY
        retro.GENESIS.update({'A': J['B'], 'B': J['A'], 'C': J['R'], 'X': J['Y'], 'Y': J['X'], 'Z': J['L']})
    c = Core(so)
    c.load(a.rom)
    p = Player(a.script)

    def buf():
        ptr = c.lib.retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM)
        return (C.c_uint8 * c.lib.retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM)).from_address(ptr)

    def rd(o):
        b = buf(); return b[o ^ 1] << 8 | b[(o + 1) ^ 1]

    def wr(o, v):
        b = buf(); b[o ^ 1] = v >> 8 & 0xFF; b[(o + 1) ^ 1] = v & 0xFF

    holds = [(int(k, 16) & 0xFFFF, int(v, 16)) for k, v in (kv.split('=') for kv in a.hold.split(',') if kv)]
    cond = None
    if a.hold_if:
        w, _, rest = a.hold_if.partition(':'); wa, wv = w.split('='); k, v = rest.split('=')
        cond = (int(wa, 16) & 0xFFFF, int(wv, 16), int(k, 16) & 0xFFFF, int(v, 16))
    pokes = {}
    for part in filter(None, a.poke.split(';')):
        fr, _, kvs = part.partition(':')
        pokes.setdefault(int(fr), []).extend((int(k, 16) & 0xFFFF, int(v, 16)) for k, v in (kv.split('=') for kv in kvs.split(',') if kv))
    with open(a.out, 'w') as out:
        for f in range(a.frames):
            n = rd(0xA280) + 1 if f else 0                # the pass the frame will run
            p.at(c, n)
            for ad, v in pokes.get(n, []): wr(ad, v)     # (pokes by pass, as the input)
            for ad, v in holds: wr(ad, v)
            if cond and rd(cond[0]) == cond[1]: wr(cond[2], cond[3])
            c.run()
            out.write('%d %s\n' % (f, ' '.join(str(rd(w)) for w in WORDS)))


def ranges(x):
    out, s, p = [], None, None
    for v in x:
        if p is None or v != p + 1:
            if s is not None: out.append(str(s) if s == p else '%d-%d' % (s, p))
            s = v
        p = v
    if s is not None: out.append(str(s) if s == p else '%d-%d' % (s, p))
    return ' '.join(out)


def compare(a):
    runs = []
    for path in (a.a, a.b):
        rows = [list(map(int, l.split())) for l in open(path)]
        first = {}
        for r in rows: first.setdefault(r[1], r)
        lags = [r[0] for i, r in enumerate(rows) if i and r[1] == rows[i - 1][1] and r[1]]
        runs.append((path, first, lags))
    (pa, fa, la), (pb, fb, lb) = runs
    both = sorted(set(fa) & set(fb))
    diff = [k for k in both if k > 100 and fa[k][2:] != fb[k][2:]]
    print('passes %d, state differs at %d%s' % (len(both), len(diff), (' from pass %d' % diff[0]) if diff else ''))
    print('%s: %d lag frames: %s' % (pa, len(la), ranges(la)))
    print('%s: %d lag frames: %s' % (pb, len(lb), ranges(lb)))


ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
sub = ap.add_subparsers(dest='cmd', required=True)
r = sub.add_parser('run')
r.add_argument('core'); r.add_argument('rom'); r.add_argument('--frames', type=int, required=True)
r.add_argument('--script', required=True); r.add_argument('--hold', default=''); r.add_argument('--hold-if', default='')
r.add_argument('--poke', default=''); r.add_argument('--out', required=True)
c = sub.add_parser('compare'); c.add_argument('a'); c.add_argument('b')
a = ap.parse_args()
run(a) if a.cmd == 'run' else compare(a)
