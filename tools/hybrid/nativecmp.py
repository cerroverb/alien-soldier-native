#!/usr/bin/env python3
"""The native game's charges against the oracle's time, frame by frame, routine by routine.

The oracle side is a VBlank capture with nested calls and times (tools/hybrid/capture.py --fn
VBlank), the native side the trace of ALIENSOLDIER_TRACE=1 ALIENSOLDIER_TRACE_CYCLES=1
ALIENSOLDIER_TRACE_CHARGES=1 (its "frame N, X cycles charged" and "charge N @ADDR" lines). For each
frame both ran, the master clocks of each routine's own time (the oracle) and of its charges (the
native, the per-count ones included) are set side by side, the frames whose totals differ by more
than --min master clocks are printed with the routines that differ most. The two games must be in
step (the same frames doing the same things), a routine the oracle runs and the native does not,
or the reverse, is a divergence, and is printed as such.

usage, nativecmp.py VBLANK.cap NATIVE.trace [--min N] [--frames LO-HI] [--top N]
"""
import argparse, collections, os, re, struct, sys
sys.path.insert(0, os.path.dirname(__file__))
from oracle import open_capture, Record, load_symbols  # noqa, E402

FRAME = 896040


def span(t):
    return (t[1] - t[0]) + (t[3] - t[2]) * FRAME


def oracle_frames(path, lo, hi):
    """frame -> {routine, own mclk}, from every record's calls by the frame each call began in"""
    out = collections.defaultdict(lambda: collections.defaultdict(int))
    with open_capture(path) as f:
        data = f.read()
    o = 0
    while o + 24 <= len(data):
        size = struct.unpack_from('<6I', data, o)[1]
        r = Record(data[o:o + size]); o += size
        if not r.time or r.time[3] < lo or r.time[2] > hi:
            continue
        calls = sorted((c for c in r.calls if c.time and not (c.pc & 0xC0000000)), key=lambda c: c.seq)
        kids = {id(c): 0 for c in calls}
        stack = []
        for c in calls:
            while stack and not (stack[-1].depth < c.depth):
                stack.pop()
            if stack:
                kids[id(stack[-1])] += span(c.time)
            stack.append(c)
        for c in calls:
            out[c.time[2]][c.pc & 0xFFFFFF] += span(c.time) - kids[id(c)]
        top = sum(span(c.time) for c in calls if c.depth == 1)
        out[r.time[2]][r.pc] += span(r.time) - top
    return out


def native_frames(path):
    """frame -> {routine, charged mclk}, a 'frame N' line closes the window of the frame before it"""
    out = collections.defaultdict(lambda: collections.defaultdict(int))
    cur = None
    for line in open(path):
        m = re.match(r'frame (\d+): (\d+) cycles charged', line)
        if m:
            cur = int(m.group(1))
            continue
        m = re.match(r'charge (\d+) @([0-9A-F]+)', line)
        if m and cur is not None:
            out[cur][int(m.group(2), 16)] += int(m.group(1)) * 7
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('cap')
    ap.add_argument('trace')
    ap.add_argument('--min', type=int, default=50000)
    ap.add_argument('--frames', default='0-100000')
    ap.add_argument('--top', type=int, default=6)
    a = ap.parse_args()
    lo, hi = (int(x) for x in a.frames.split('-'))
    names = {v: k for k, v in load_symbols().items()}
    nm = lambda pc: names.get(pc, '%05X' % pc)
    ora = oracle_frames(a.cap, lo, hi)
    nat = native_frames(a.trace)
    both = sorted(f for f in ora if f in nat and lo <= f <= hi)
    print('%d frames in both; oracle frames %d-%d, native %d-%d' % (len(both), min(ora), max(ora), min(nat), max(nat)))
    err = []
    for f in both:
        o, n = ora[f], nat[f]
        to, tn = sum(o.values()), sum(n.values())
        err.append(abs(to - tn))
        if abs(to - tn) < a.min:
            continue
        rows = sorted(set(o) | set(n), key=lambda pc: -abs(o.get(pc, 0) - n.get(pc, 0)))[:a.top]
        print('frame %d: oracle %d, native %d (%+d): %s' % (f, to, tn, tn - to,
              '; '.join('%s %d/%d%s' % (nm(pc), o.get(pc, 0), n.get(pc, 0), ' only oracle' if pc not in n else ' only native' if pc not in o else '') for pc in rows)))
    if err:
        err.sort()
        print('median |difference| %d master clocks, 90%% %d' % (err[len(err) // 2], err[len(err) * 9 // 10]))


if __name__ == '__main__':
    main()
