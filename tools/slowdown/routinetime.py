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
prints each routine's segments, how many, the native's mean error (master clocks), the mean of
its size, BlastEm's mean time, most error first. BlastEm is BLASTEM (default
/home/user/refs/blastem/libblastem.so, built by tools/patches/blastem-hooks.sh), the native
build/aliensoldier (BIN) with --slowdown on."""
import argparse, os, struct, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'oracle'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'hybrid'))
VBLANK = 0xA7A
BLASTEM = os.environ.get('BLASTEM', '/home/user/refs/blastem/libblastem.so')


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
    cmd = [os.environ.get('BIN', os.path.join(ROOT, 'build', 'aliensoldier')), '--headless', '--slowdown', 'on',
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
        m = frames[f][1:]
        # (a routine whose entry is also a loop's start, as ReadPads' wait for the Z80's bus, the
        # loop's passes hit it again on BlastEm, the first is the entry)
        m = [x for i, x in enumerate(m) if not i or x[0] != m[i - 1][0]]
        out.setdefault(frames[f][0], m)
    return out


def compare(a):
    nat, bla = load(a.a), load(a.b)
    # (the addresses both runs mark, the native's own marks in vblank.c are not hooked on BlastEm,
    # and a point the native has no cost for is never marked there)
    both = {p for v in nat.values() for p, _ in v} & {p for v in bla.values() for p, _ in v}
    nat = {n: [m for m in v if m[0] in both] for n, v in nat.items()}
    bla = {n: [m for m in v if m[0] in both] for n, v in bla.items()}
    names = {ad: nm for ad, (nm, _) in costs().items()}
    names[VBLANK] = 'VBlank'
    st = {}
    same = parted = 0
    for n in sorted(set(nat) & set(bla)):
        if n < a.start or (a.end is not None and n > a.end): continue
        x, y = nat[n], bla[n]
        if [p for p, _ in x] != [p for p, _ in y]: parted += 1; continue
        same += 1
        for i in range(len(x) - 1):
            e = (x[i + 1][1] - x[i][1]) - (y[i + 1][1] - y[i][1])
            s = st.setdefault(x[i][0], [0, 0, 0, 0])
            s[0] += 1; s[1] += e; s[2] += abs(e); s[3] += y[i + 1][1] - y[i][1]
    print('passes with the same marks %d, parted %d' % (same, parted))
    print('%-8s %-28s %7s %9s %9s %9s %12s' % ('address', 'routine', 'count', 'mean err', 'mean |e|', 'blastem', 'sum |e|'))
    for ad, s in sorted(st.items(), key=lambda kv: -kv[1][2])[:a.show]:
        print('%06X   %-28s %7d %9.1f %9.1f %9.1f %12d' % (ad, names.get(ad, '?'), s[0], s[1] / s[0], s[2] / s[0], s[3] / s[0], s[2]))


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
