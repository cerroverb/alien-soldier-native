#!/usr/bin/env python3
"""The 68k's time per routine from timed captures (flags bit 5, tools/hybrid/oracle_shim.c), for
each routine, its own cost (its time less its callees') per call, in master clocks (7 a 68k
cycle), from the records and every nested block. Prints, per routine, the calls seen, the own
cost's median, least and most, and the total cost's median, for the native game's cost model.

A frame's budget is 896,040 master clocks (NTSC). A frame whose vertical-blank code runs past it
is a lag frame, the next vertical blank enters with v_frameReady 0 and takes its short path.

usage, cycles.py FILE.cap... [--json OUT] [--costs OUT] [--top N]
--costs writes the cost model the native game charges (tools/hybrid/costs.txt), a line a
routine, its address, its own cost's median and the calls it was seen in.
"""
import argparse, json, os, statistics, struct, sys
sys.path.insert(0, os.path.dirname(__file__))
from oracle import open_capture, Record, load_symbols  # noqa, E402

FRAME = 896040


def span(t):
    return (t[1] - t[0]) + (t[3] - t[2]) * FRAME


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('files', nargs='+')
    ap.add_argument('--json', default='')
    ap.add_argument('--costs', default='')
    ap.add_argument('--top', type=int, default=40)
    a = ap.parse_args()
    names = {v: k for k, v in load_symbols().items()}
    own, total = {}, {}
    for path in a.files:
        with open_capture(path) as f:
            data = f.read()
        o = 0
        while o + 24 <= len(data):
            size = struct.unpack_from('<6I', data, o)[1]
            r = Record(data[o:o + size])
            o += size
            if r.time is None:
                continue
            calls = sorted((c for c in r.calls if c.time and c.pc < 0x20000000), key=lambda c: c.seq)
            # a block's children, the blocks of depth + 1 that start inside it (entry order)
            kids = {id(c): 0 for c in calls}
            stack = []
            for c in calls:
                while stack and not (stack[-1].depth < c.depth):
                    stack.pop()
                if stack:
                    kids[id(stack[-1])] += span(c.time)
                stack.append(c)
            for c in calls:
                t = span(c.time)
                own.setdefault(c.pc, []).append(t - kids[id(c)])
                total.setdefault(c.pc, []).append(t)
            top = sum(span(c.time) for c in calls if c.depth == 1)
            own.setdefault(r.pc, []).append(span(r.time) - top)
            total.setdefault(r.pc, []).append(span(r.time))
    rows = []
    for pc, v in own.items():
        rows.append((pc, names.get(pc, 'sub_%05X' % pc), len(v), statistics.median(v), min(v), max(v), statistics.median(total[pc])))
    rows.sort(key=lambda x: -x[3] * x[2])
    print('%-26s %7s %9s %9s %9s %9s' % ('routine', 'calls', 'own med', 'own min', 'own max', 'total med'))
    for pc, n, k, med, lo, hi, tmed in rows[:a.top]:
        print('%-26s %7d %9d %9d %9d %9d' % (n, k, med, lo, hi, tmed))
    if a.costs:
        with open(a.costs, 'w') as f:
            f.write('# a routine a line: its address, the median of its own 68k cycles (master clocks / 7) a call,\n'
                    '# the calls seen (tools/hybrid/cycles.py --costs, from timed captures)\n')
            for pc, n, k, med, lo, hi, tmed in sorted(rows):
                f.write('%06X %d %d %s\n' % (pc, max(0, int(med)) // 7, k, n))
    if a.json:
        json.dump({('%06X' % pc): {'name': n, 'calls': k, 'own': med, 'min': lo, 'max': hi, 'total': tmed} for pc, n, k, med, lo, hi, tmed in rows},
                  open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
