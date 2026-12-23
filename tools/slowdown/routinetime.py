#!/usr/bin/env python3
"""Routines ranked by how far the native game's time for them is from BlastEm's, the input by
logic pass on both (as logictime.py). Both runs stop at the same routine entries (BlastEm's
hooks, the native's marks, ALIENSOLDIER_MARK_FNS), a segment runs from one entry to the next
inside the same frame. Where a pass makes the same entries in the same order on both, each
segment's native time less BlastEm's is put on the routine it starts at, passes that part (other
paths, lag frames) are left out.

    tools/slowdown/routinetime.py blastem|native ROM --frames N --script FILE [--hold ...] [--hold-if ...] [--points A,B,..|--top N] --out FILE
    tools/slowdown/routinetime.py compare NATIVE BLASTEM [--from PASS] [--to PASS] [--show N]

The points, --points (hex), or the --top N routines of tools/hybrid/costs.txt by their whole
time (the median a call times the calls), the vertical blank handler's entry always among them.
BlastEm cannot stop at some instructions, those are left out and listed (give the native the
list printed, as --points, for the same segments).
A run's output, a line a mark (pass, frame, address, master clocks into the frame). compare
prints each routine's whole time (its entry to the first mark after its return, which the
native marks) and each segment, how many, the native's median error (master clocks), its mean,
the mean of its size, BlastEm's mean time, the error's sum, the largest median times the count
first. An interrupt that falls in a segment on one run and in the next on the other adds its
handler's time (3,700-5,100 master clocks for stage 1's) to a few calls each side, the median
leaves those out, the mean does not. BlastEm is BLASTEM (default
../refs/blastem/libblastem.so, built by tools/patches/blastem-hooks.sh), the native
build/aliensoldier (BIN) with --slowdown on (SLOWDOWN, exact for the cartridge's code as C)."""
import argparse, os, struct, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'oracle'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'hybrid'))
VBLANK = 0xA7A
BLASTEM = os.environ.get('BLASTEM', '../refs/blastem/libblastem.so')


def costs():
    """costs.txt, address -> (name, whole time)"""
    d = {}
    for l in open(os.path.join(ROOT, 'tools', 'hybrid', 'costs.txt')):
        if l.startswith('#') or not l.strip(): continue
        f = l.split()
        d[int(f[0], 16)] = (f[4] if len(f) > 4 else f[0], int(f[1]) * int(f[3]))
    return d


def points(a):
    if a.points: p = [int(x, 16) for x in a.points.split(',') if x]
    else: p = [ad for ad, _ in sorted(costs().items(), key=lambda kv: -kv[1][1])[:a.top]]
    if VBLANK not in p: p.insert(0, VBLANK)
    return p


def run_blastem(a, pts):
    import retro
    from retro import Core
    from script import Player
    J = retro.JOY
    retro.GENESIS.update({'A': J['B'], 'B': J['A'], 'C': J['R'], 'X': J['Y'], 'Y': J['X'], 'Z': J['L']})
    log = tempfile.NamedTemporaryFile(suffix='.hooks', delete=False).name
    os.environ['BLASTEM_HOOKS'] = '%s:%s' % (log, ','.join('%X' % p for p in pts))
    c = Core(BLASTEM)
    c.load(a.rom)
    p = Player('@' + a.script)
    holds = [(int(k, 16), int(v, 16)) for k, v in (kv.split('=') for kv in a.hold.split(',') if kv)]
    cond = None
    if a.hold_if:
        w, _, rest = a.hold_if.partition(':'); wa, wv = w.split('='); k, v = rest.split('=')
        cond = (int(wa, 16), int(wv, 16), int(k, 16), int(v, 16))
    passes = []
    for f in range(a.frames):
        n = c.peek_w(0xFFA280) + 1 if f else 0
        p.at(c, n)
        for ad, v in holds: c.poke_w(ad, v)
        if cond and c.peek_w(cond[0]) == cond[1]: c.poke_w(cond[2], cond[3])
        passes.append(c.peek_w(0xFFA280) + 1)    # (the pass the frame's handler runs, the count before it)
        c.run()
    del c
    d = open(log, 'rb').read()
    out = open(a.out, 'w')
    for i in range(0, len(d) - 11, 12):
        frame, pc, cyc = struct.unpack_from('<3I', d, i)
        if pc & 0xF0000000: continue             # (the refresh, bank and H-interrupt counts after each hit)
        f = frame - 1                            # (the hooks' frame counts from 1)
        n = passes[f] if 0 <= f < len(passes) else -1
        out.write('%d %d %X %d\n' % (n, f, pc, cyc))
    os.unlink(log)


def run_native(a, pts):
    log = tempfile.NamedTemporaryFile(suffix='.marks', delete=False).name
    cmd = [os.environ.get('BIN', os.path.join(ROOT, 'build', 'aliensoldier')), '--headless', '--slowdown', os.environ.get('SLOWDOWN', 'on'),
           '--frames', str(a.frames), '--rom', a.rom, '--input', a.script, '--input-by-pass']
    if a.hold: cmd += ['--hold', a.hold]
    if a.hold_if: cmd += ['--hold-if', a.hold_if]
    env = dict(os.environ, ALIENSOLDIER_MARKS=log, ALIENSOLDIER_MARK_FNS=','.join('%X' % p for p in pts if p != VBLANK))
    subprocess.run(cmd, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    out = open(a.out, 'w')
    for l in open(log):
        n, f, pc, t = l.split()[:4]
        out.write('%s %s %s %s\n' % (n, f, pc, t))
    os.unlink(log)


def load(path):
    """pass -> [(address, time)], each frame's marks under the pass of its first (the native's
    count moves on inside the frame), the first frame for a pass"""
    frames = {}
    for l in open(path):
        n, f, pc, t = l.split()
        frames.setdefault(int(f), [int(n)]).append((int(pc, 16), int(t)))
    out = {}
    for f in sorted(frames):
        out.setdefault(frames[f][0], frames[f][1:])
    return out


EXIT = 0x1000000


def compare(a):
    nat, bla = load(a.a), load(a.b)
    # (the addresses both runs mark, the native's own marks in vblank.c are not hooked on BlastEm,
    # and a point the native has no cost for is never marked there, the native's returns are kept
    # for the routines' whole times)
    both = {p for v in nat.values() for p, _ in v} & {p for v in bla.values() for p, _ in v}
    nat = {n: [m for m in v if m[0] & ~EXIT in both] for n, v in nat.items()}
    bla = {n: [m for m in v if m[0] in both] for n, v in bla.items()}
    # (a routine whose entry is also a loop's start, as ReadPads' wait for the Z80's bus, BlastEm
    # hits it again each pass of the loop, far more often than the native enters it, there the
    # first of hits in a row is the entry)
    cn, cb = {}, {}
    for v in nat.values():
        for p, _ in v: cn[p] = cn.get(p, 0) + 1
    for v in bla.values():
        for p, _ in v: cb[p] = cb.get(p, 0) + 1
    loops = {p for p in cb if cb[p] > 1.2 * cn.get(p, 0)}
    bla = {n: [m for i, m in enumerate(v) if not (i and m[0] in loops and v[i - 1][0] == m[0])] for n, v in bla.items()}
    if loops: print('loop starts:', ' '.join('%X' % p for p in sorted(loops)))
    # (a mark made twice at once, a routine the native marks in vblank.c and as a point)
    nat = {n: [m for i, m in enumerate(v) if not (i and v[i - 1] == m)] for n, v in nat.items()}
    # (points hit a different number of times on the two in more than 5% of the passes, code run
    # into without a call on the cartridge, as RemapButtons into CopyBit, or a loop's start the
    # native does not see, left out)
    common = {n for n in set(nat) & set(bla) if n >= a.start and (a.end is None or n <= a.end)}
    odd = {}
    for n in common:
        cx, cy = {}, {}
        for p, _ in nat[n]:
            if not p & EXIT: cx[p] = cx.get(p, 0) + 1
        for p, _ in bla[n]: cy[p] = cy.get(p, 0) + 1
        for p in set(cx) | set(cy):
            if cx.get(p, 0) != cy.get(p, 0): odd[p] = odd.get(p, 0) + 1
    drop = {p for p, k in odd.items() if k > 0.05 * len(common)}
    if drop:
        print('left out (hit unlike on the two):', ' '.join('%X' % p for p in sorted(drop)))
        nat = {n: [m for m in v if m[0] & ~EXIT not in drop] for n, v in nat.items()}
        bla = {n: [m for m in v if m[0] not in drop] for n, v in bla.items()}
    names = {ad: nm for ad, (nm, _) in costs().items()}
    names[VBLANK] = 'VBlank'
    seg, whole = {}, {}
    same = parted = 0
    def add(st, ad, e, b):
        s = st.setdefault(ad, [0, 0, 0, 0, []])
        s[0] += 1; s[1] += e; s[2] += abs(e); s[3] += b; s[4].append(e)
    for n in sorted(set(nat) & set(bla)):
        if n < a.start or (a.end is not None and n > a.end): continue
        x, y = [m for m in nat[n] if not m[0] & EXIT], bla[n]
        if [p for p, _ in x] != [p for p, _ in y]: parted += 1; continue
        same += 1
        for i in range(len(x) - 1):
            add(seg, x[i][0], (x[i + 1][1] - x[i][1]) - (y[i + 1][1] - y[i][1]), y[i + 1][1] - y[i][1])
        # a routine's whole time, from its entry to the first entry after its return (the
        # native's return mark, the same entry on BlastEm)
        stack, k = [], 0
        for ad, _ in nat[n]:
            if ad & EXIT:
                if stack and stack[-1][0] == ad & ~EXIT:
                    i = stack.pop()[1]
                    if k < len(x): add(whole, x[i][0], (x[k][1] - x[i][1]) - (y[k][1] - y[i][1]), y[k][1] - y[i][1])
            else:
                stack.append((ad, k)); k += 1
    print('passes with the same marks %d, parted %d' % (same, parted))
    for title, st in (('whole routines (entry to the first mark after the return)', whole), ('segments (entry to the next mark)', seg)):
        print(title)
        print('%-8s %-28s %7s %9s %9s %9s %9s %12s' % ('address', 'routine', 'count', 'median', 'mean err', 'mean |e|', 'blastem', 'sum err'))
        for s in st.values(): s[4] = sorted(s[4])[len(s[4]) // 2]
        for ad, s in sorted(st.items(), key=lambda kv: -abs(kv[1][4] * kv[1][0]))[:a.show]:
            print('%06X   %-28s %7d %9d %9.1f %9.1f %9.1f %12d' % (ad, names.get(ad, '?'), s[0], s[4], s[1] / s[0], s[2] / s[0], s[3] / s[0], s[1]))


ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
ap.add_argument('what'); ap.add_argument('a'); ap.add_argument('b', nargs='?')
ap.add_argument('--frames', type=int); ap.add_argument('--script'); ap.add_argument('--hold', default='')
ap.add_argument('--hold-if', default=''); ap.add_argument('--out')
ap.add_argument('--points', default=''); ap.add_argument('--top', type=int, default=60)
ap.add_argument('--from', dest='start', type=int, default=0); ap.add_argument('--to', dest='end', type=int)
ap.add_argument('--show', type=int, default=40)
a = ap.parse_args()


def blastem_safe(a, pts):
    """BlastEm with the points it can stop at, a breakpoint on some instructions stops its JIT (an
    illegal instruction, the reference build too), so each run is a child process and the points
    that stop it are found by halves and left out (said on stderr, the native leaves them out too
    when given the same --points)"""
    def run(p, out):
        cmd = [sys.executable, os.path.abspath(__file__), '_blastem', a.rom, '--frames', str(a.frames), '--script', a.script,
               '--hold', a.hold, '--hold-if', a.hold_if, '--points', ','.join('%X' % x for x in p), '--out', out]
        return subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0
    def bad(p):
        if run(p, os.devnull): return []
        if len(p) == 1: return p
        h = len(p) // 2
        return bad(p[:h]) + bad(p[h:])
    if run(pts, a.out): return pts
    b = [x for x in bad([x for x in pts if x != VBLANK]) if x != VBLANK]
    sys.stderr.write('left out (BlastEm stops there): %s\n' % ','.join('%X' % x for x in b))
    good = [x for x in pts if x not in b]
    if not run(good, a.out): sys.exit('BlastEm still stops')
    sys.stderr.write('points: %s\n' % ','.join('%X' % x for x in good))
    return good


if a.what == 'compare': compare(a)
else:
    a.rom = a.a
    a.script = a.script.lstrip('@')
    if a.what == '_blastem': run_blastem(a, points(a))
    elif a.what == 'blastem': blastem_safe(a, points(a))
    else: run_native(a, points(a))
