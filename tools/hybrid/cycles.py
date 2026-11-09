#!/usr/bin/env python3
"""The 68k's time per routine from timed captures (flags bit 5, tools/hybrid/oracle_shim.c), for
each routine, its own cost (its time less its callees') per call, in master clocks (7 a 68k
cycle), from the records and every nested block. Prints, per routine, the calls seen, the own
cost's median, least and most, and the total cost's median, for the native game's cost model.

A frame's budget is 896,040 master clocks (NTSC). A frame whose vertical-blank code runs past it
is a lag frame, the next vertical blank enters with v_frameReady 0 and takes its short path.

usage, cycles.py FILE.cap... [--json OUT] [--costs OUT] [--top N] [--stat median|mean]
--costs writes the cost model the native game charges (tools/hybrid/costs.txt), a line a
routine, its address, its own cost (--stat, the median, or the mean, which a frame's sum of
charges wants when a routine's time is skewed by its branches) and the calls it was seen in.

A record taken without the call log (its routine's callees not logged, as the vb_*.cap captures
of the vertical blank) has the callees' time in its own, such records are left out for the
routines seen with callees elsewhere.
"""
import argparse, json, os, statistics, struct, sys
sys.path.insert(0, os.path.dirname(__file__))
from oracle import open_capture, Record, load_symbols  # noqa, E402

FRAME = 896040


def span(t):
    return (t[1] - t[0]) + (t[3] - t[2]) * FRAME


def at(t):
    return t[2] * FRAME + t[0]


def read_all(path):
    """the capture's bytes, what there is of one cut short (a capture still being written)"""
    parts = []
    with open_capture(path) as f:
        try:
            while True:
                chunk = f.read(1 << 24)
                if not chunk:
                    break
                parts.append(chunk)
        except EOFError:
            print('%s: cut short' % path, file=sys.stderr)
    return b''.join(parts)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('files', nargs='+')
    ap.add_argument('--json', default='')
    ap.add_argument('--costs', default='')
    ap.add_argument('--top', type=int, default=40)
    ap.add_argument('--stat', choices=('median', 'mean'), default='median')
    a = ap.parse_args()
    names = {v: k for k, v in load_symbols().items()}
    own, total = {}, {}
    pre = {}                              # a call's own time before its first callee (all of it, with none)
    alone, with_kids = {}, set()          # the records without the call log, by routine, the routines seen with callees
    for path in a.files:
        data = read_all(path)
        o = 0
        while o + 24 <= len(data):
            size = struct.unpack_from('<6I', data, o)[1]
            if o + size > len(data):
                break
            r = Record(data[o:o + size])
            o += size
            if r.time is None:
                continue
            # the routines and the interrupts (a vertical blank's handler, pc | 0x20000000, with
            # the frame's logic inside it, its time is not the interrupted routine's own)
            calls = sorted((c for c in r.calls if c.time and not c.pc & 0xC0000000), key=lambda c: c.seq)
            # a block's children, the blocks of depth + 1 that start inside it (entry order)
            kids = {id(c): 0 for c in calls}
            first = {}                    # a block's first child's start
            stack = []
            for c in calls:
                while stack and not (stack[-1].depth < c.depth):
                    stack.pop()
                if stack:
                    kids[id(stack[-1])] += span(c.time)
                    first.setdefault(id(stack[-1]), at(c.time))
                stack.append(c)
            for c in calls:
                if c.pc & 0x20000000:
                    continue
                t = span(c.time)
                own.setdefault(c.pc, []).append(t - kids[id(c)])
                total.setdefault(c.pc, []).append(t)
                pre.setdefault(c.pc, []).append(first[id(c)] - at(c.time) if id(c) in first else t - kids[id(c)])
            top = sum(span(c.time) for c in calls if c.depth == 1)
            firsts = [at(c.time) for c in calls if c.depth == 1]
            pre.setdefault(r.pc, []).append(min(firsts) - at(r.time) if firsts else span(r.time) - top)
            if not r.calls:
                alone.setdefault(r.pc, []).append(span(r.time))
                continue
            if any(not c.pc & 0x20000000 for c in calls):
                with_kids.add(r.pc)
            own.setdefault(r.pc, []).append(span(r.time) - top)
            total.setdefault(r.pc, []).append(span(r.time))
    for pc, v in alone.items():
        if pc not in with_kids:
            own.setdefault(pc, []).extend(v)
            total.setdefault(pc, []).extend(v)
            pre.setdefault(pc, []).extend(v)
    stat = statistics.median if a.stat == 'median' else statistics.mean
    rows = []
    for pc, v in own.items():
        rows.append((pc, names.get(pc, 'sub_%05X' % pc), len(v), stat(v), min(v), max(v), statistics.median(total[pc])))
    rows.sort(key=lambda x: -x[3] * x[2])
    print('%-26s %7s %9s %9s %9s %9s' % ('routine', 'calls', 'own med', 'own min', 'own max', 'total med'))
    for pc, n, k, med, lo, hi, tmed in rows[:a.top]:
        print('%-26s %7d %9d %9d %9d %9d' % (n, k, med, lo, hi, tmed))
    if a.costs:
        with open(a.costs, 'w') as f:
            f.write('# a routine a line: its address, the %s of its own 68k cycles (master clocks / 7) a call, the\n'
                    '# part of them before its first callee (charged as it is entered, the rest as it returns), the\n'
                    '# calls seen (tools/hybrid/cycles.py --costs --stat %s, from timed captures)\n' % (a.stat, a.stat))
            for pc, n, k, med, lo, hi, tmed in sorted(rows):
                p = max(0, min(int(med), int(stat(pre[pc])))) // 7 if pc in pre else max(0, int(med)) // 7
                f.write('%06X %d %d %d %s\n' % (pc, max(0, int(med)) // 7, p, k, n))
    if a.json:
        json.dump({('%06X' % pc): {'name': n, 'calls': k, 'own': med, 'min': lo, 'max': hi, 'total': tmed} for pc, n, k, med, lo, hi, tmed in rows},
                  open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
