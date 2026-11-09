#!/usr/bin/env python3
"""The cost model checked offline against the oracle's timed VBlank captures (out/cycles/*.cap).

For each record (a frame's VBlank with its nested calls and their times) the frame's cost is
predicted as the native game would charge it, each ported routine's median (tools/hybrid/costs.txt,
tools/gen_cycles.py), the fixed parts of tools/hybrid/costs_fixed.txt plus the per-count terms the
routines' C charges in their loops, computed here from the record (MODELS), and the DMAs from the
recorded control-port writes as native/hal_native.c charges them. The prediction is compared with
the actual span, the median absolute error, and the lag frames (an actual span over a frame, or
the next record entering with v_frameReady 0) predicted, missed and false.

A record's nested vertical blank (a lag frame's, pc $20000A7A) and what runs inside it belong to
the next frame, left out of both sides.

usage, lagcheck.py FILE.cap... [--rom ROM] [--residuals N] [--frames LO-HI] [--missed]
--residuals N prints the N routines whose own time differs most from the model over the lag and
near-lag frames (the sum of |own - model|), --missed prints every lag frame missed or false with
its actual and predicted cost.
"""
import argparse, glob, gzip, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import protos  # noqa, E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
FRAME = 896040
NREGS = 18
IO_FLAGS = 0xC0000000
IRQ_FLAG = 0x20000000
VBLANK = 0xA7A

v_frameReady = 0xF704                   # (src/symbols_gen.h)
v_drawCount = 0xF75A
v_drawList = 0xED00
OBJECTS, OBJECTS_END = 0xC620, 0xDCA0


def load_symbols():
    """name -> address from src/symbols_gen.h (the disassembly's table may not be built)"""
    syms = {}
    for line in open(os.path.join(ROOT, 'src', 'symbols_gen.h')):
        m = re.match(r'#define SYM_(\w+) 0x([0-9A-Fa-f]+)u', line) or re.match(r'\s+(v_\w+) = 0x([0-9A-Fa-f]+),', line)
        if m:
            syms[m.group(1)] = int(m.group(2), 16)
    return syms


def load_costs(ported):
    """address -> cycles a call as native/cycles.c charges it (the ported routines only)"""
    costs = {}
    for path in ('costs.txt', 'costs_fixed.txt'):
        for line in open(os.path.join(ROOT, 'tools', 'hybrid', path)):
            if line.startswith('#') or not line.strip():
                continue
            f = line.split()
            costs[int(f[0], 16)] = int(f[1])
    return {a: c for a, c in costs.items() if a in ported}


def w16(m, a):
    return m[a] << 8 | m[a + 1]


def live_objects(ram):
    return sum(1 for s in range(OBJECTS, OBJECTS_END, 0x60) if ram[s] | ram[s + 1])


class Model:
    """The per-count charges the routines' C makes (cpu_charge in their loops), for a routine's
    address, the cycles charged a count (counts from the record's ram_in, the call's registers at
    entry and the ROM, the record's RAM is the frame's at its start, close enough to the
    routine's)."""

    def __init__(self, rom, syms):
        self.rom = rom
        self.syms = syms
        self.terms = {
            syms['CollideLists']: self.collide,
            syms['RunObjects']: lambda ram, regs: 125 * live_objects(ram),
            syms['BuildSprites']: lambda ram, regs: 154 * w16(ram, v_drawCount),
            syms['DrawMapping']: lambda ram, regs: 225 * self.pieces(regs[12], 6),
            syms['ShotsHitTargets']: self.shots_targets,
            syms['FlashColours']: self.flash,
        }

    def bus16(self, ram, a):
        a &= 0xFFFFFF
        return w16(ram, a & 0xFFFF) if a >= 0xFF0000 else w16(self.rom, a)

    def pieces(self, a4, step):
        a4 &= 0xFFFFFF
        rom, n = self.rom, 0
        while a4 + step <= len(rom) and n < 80:
            n += 1
            if rom[a4] & 0x80:
                break
            a4 += step
        return n

    def collide(self, ram, regs):
        """130 an object, 189 more a hostile listed this frame (one slot in two), 210 a target"""
        c = 0
        parity = ram[self.syms['v_gameFrames'] + 1] & 1
        for n, s in enumerate(range(OBJECTS, OBJECTS_END, 0x60)):
            if not ram[s] | ram[s + 1]:
                continue
            kind = ram[s + 0x21]
            c += 130
            if kind & 0x42 and parity != ((59 - n) & 1):
                c += 189
            if kind & 0x90:
                c += 210
        return c

    def shots_targets(self, ram, regs):
        """63 a target checked by each of the four shots at a5 that collides (bit 6 of +$21)"""
        targets = w16(ram, self.syms['v_targetCount'])
        if targets >= 0x8000:
            return 0
        shots = regs[13] & 0xFFFF
        active = sum(1 for k in range(4) if w16(ram, (shots + 0xC0 * k) & 0xFFFF) and ram[(shots + 0xC0 * k + 0x21) & 0xFFFF] & 0x40)
        return 63 * active * (targets + 1)

    def flash(self, ram, regs):
        """189 a colour of the list at a2, when a flash runs"""
        if not w16(ram, self.syms['v_flashTimer']) and not ram[self.syms['v_flashFlags']] & 1:
            return 0
        return 189 * (self.bus16(ram, regs[10]) + 1)


def records(path):
    """(pc, frame, flags, ram_in, time, calls) a record, parsing only what the model needs, a call
    is (pc, depth, seq, regs_in or None, time)"""
    f = open(path, 'rb')
    if f.read(2) == b'\x1f\x8b':
        f.seek(0)
        f = gzip.GzipFile(fileobj=f)
    else:
        f.seek(0)
    while True:
        hdr = f.read(24)
        if len(hdr) < 24:
            return
        magic, total, pc, frame, flags, n_calls = struct.unpack('<6I', hdr)
        blob = f.read(total - 24)
        o = NREGS * 8
        ram_in = blob[o:o + 0x10000]
        o += 0x20000
        if not flags & 32:
            continue
        time = struct.unpack_from('<4I', blob, o); o += 16
        calls = []
        for _ in range(n_calls):
            cpc, depth, seq = struct.unpack_from('<3I', blob, o); o += 12
            regs = struct.unpack_from('<%dI' % NREGS, blob, o) if (cpc & IO_FLAGS or (cpc & 0xFFFFFF) in NEED_REGS) else None
            o += NREGS * 8 + 16
            nd, = struct.unpack_from('<I', blob, o); o += 4 + 4 * nd
            calls.append((cpc, depth & 0x7FFFFFFF, seq, regs, struct.unpack_from('<4I', blob, o)))
            o += 16
        calls.sort(key=lambda c: c[2])
        yield pc, frame, flags, ram_in, time, calls


NEED_REGS = set()


def span(t):
    return (t[1] - t[0]) + (t[3] - t[2]) * FRAME


class Vdp:
    """The DMAs charged as native/hal_native.c charges them, from the control-port writes"""

    def __init__(self):
        self.regs = {1: 0x74, 23: 0}
        self.first = 0

    def command(self, cmd):
        if not cmd & 0x80 or not self.regs[1] & 0x10 or self.regs[23] & 0x80:
            return 0
        words = (self.regs.get(19, 0) | self.regs.get(20, 0) << 8) or 0x10000
        cd = (cmd >> 30 & 3) | (cmd >> 2 & 0x3C)
        mclk = 277 + words * 3342 // 100 if (cd & 7) == 1 else words * 234 // 10
        return mclk // 7

    def setreg(self, v):
        if v >> 14 == 2:
            self.regs[v >> 8 & 0x1F] = v & 0xFF

    def write(self, value, width):
        if width == 4:
            self.first = 0
            self.setreg(value >> 16)
            self.setreg(value & 0xFFFF)
            return self.command(value) if value >> 30 != 2 else 0
        value &= 0xFFFF
        self.setreg(value)
        if self.first:
            cmd = self.first << 16 | value
            self.first = 0
            return self.command(cmd)
        if value >> 14 != 2:
            self.first = value
        return 0


def frame_cost(rec, costs, model, detail=None):
    """(actual, predicted) master clocks of the record's frame, the nested vertical blank left out,
    detail, a dict, collects per routine the own and modelled master clocks"""
    pc, frame, flags, ram, time, calls = rec
    actual = span(time)
    predicted = costs.get(pc, 0) * 7
    vdp = Vdp()
    irq_depth = None
    kids = {}
    stack = []
    for i, (cpc, depth, seq, regs, t) in enumerate(calls):
        if irq_depth is not None:
            if depth > irq_depth:
                continue
            irq_depth = None
        if cpc & IRQ_FLAG:
            irq_depth = depth
            actual -= span(t)
            continue
        if cpc & IO_FLAGS:
            if cpc & 0x40000000 and (cpc & 0xFFFFFE) == 0xC00004:
                c = vdp.write(regs[0], regs[1]) * 7
                predicted += c
                if detail is not None:
                    d = detail.setdefault('dma', [0, 0, 0]); d[1] += c; d[2] += 1
            continue
        c = costs.get(cpc, 0) * 7
        term = model.terms.get(cpc)
        if term:
            c += term(ram, regs) * 7
        predicted += c
        if detail is not None:
            while stack and not stack[-1][1] < depth:
                stack.pop()
            if stack:
                kids[stack[-1][0]] = kids.get(stack[-1][0], 0) + span(t)
            stack.append((i, depth))
            kids.setdefault(i, 0)
            d = detail.setdefault(cpc, [0, 0, 0]); d[1] += c; d[2] += 1
            detail.setdefault('_own', []).append((i, cpc, t))
    if detail is not None:
        top = 0
        for i, cpc, t in detail.pop('_own'):
            detail[cpc][0] += span(t) - kids[i]
            if calls[i][1] == 1:
                top += span(t)
        d = detail.setdefault(pc, [0, 0, 0]); d[0] += actual - top; d[1] += costs.get(pc, 0) * 7; d[2] += 1
    return actual, predicted


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('files', nargs='+')
    ap.add_argument('--rom', default=os.path.join(ROOT, 'Alien Soldier (J) [!].bin'))
    ap.add_argument('--residuals', type=int, default=0)
    ap.add_argument('--frames', default='', help='LO-HI: the frames to take')
    ap.add_argument('--missed', action='store_true')
    ap.add_argument('--near', type=int, default=100000, help='a heavy frame: within this many master clocks of the frame (--residuals)')
    a = ap.parse_args()
    syms = load_symbols()
    names = {v: k for k, v in syms.items()}
    ported = protos.load(*sorted(glob.glob(os.path.join(ROOT, 'src', '*.h'))))
    costs = load_costs(ported)
    model = Model(open(a.rom, 'rb').read(), syms)
    NEED_REGS.update(pc for pc, t in model.terms.items())
    lo, hi = (int(x) for x in a.frames.split('-')) if a.frames else (0, 1 << 30)
    errs, missed, false, hit, heavy, lag_actual, nrec = [], [], [], 0, {}, 0, 0
    for path in a.files:
        rows = []                                         # (record, actual, predicted, v_frameReady at entry)
        for rec in records(path):
            pc, frame, flags, ram, time, calls = rec
            if pc != VBLANK or not lo <= frame < hi:
                continue
            act, pred = frame_cost(rec, costs, model)
            rows.append((rec, act, pred, ram[v_frameReady] | ram[v_frameReady + 1]))
        for i, (rec, pa, pp, ready) in enumerate(rows):
            if pa <= FRAME and i + 1 < len(rows) and rows[i + 1][0][1] == rec[1] + 1 and not rows[i + 1][3]:
                pa = FRAME + 1                            # (the next frame's vertical blank found the logic running)
            lag, plag = pa > FRAME, pp > FRAME
            lag_actual += lag
            nrec += 1
            errs.append(abs(pa - pp))
            if lag and plag:
                hit += 1
            elif lag:
                missed.append((path, rec[1], pa, pp))
            elif plag:
                false.append((path, rec[1], pa, pp))
            if a.residuals and (lag or plag or abs(pa - FRAME) < a.near):
                d = {}
                frame_cost(rec, costs, model, d)
                for k, (own, mod, n) in d.items():
                    h = heavy.setdefault(k, [0, 0, 0, 0])
                    h[0] += abs(own - mod); h[1] += own; h[2] += mod; h[3] += n
    errs.sort()
    print('%d frames: median |error| %d master clocks (90%% %d); lag frames %d: predicted %d, missed %d, false %d'
          % (nrec, errs[len(errs) // 2] if errs else 0, errs[len(errs) * 9 // 10] if errs else 0, lag_actual, hit, len(missed), len(false)))
    if a.missed:
        for path, frame, pa, pp in missed:
            print('  missed %s frame %d: actual %d predicted %d' % (os.path.basename(path), frame, pa, pp))
        for path, frame, pa, pp in false:
            print('  false  %s frame %d: actual %d predicted %d' % (os.path.basename(path), frame, pa, pp))
    if a.residuals:
        rows = sorted(heavy.items(), key=lambda kv: -kv[1][0])[:a.residuals]
        print('%-8s %-24s %10s %10s %10s %6s   (over the lag and near-lag frames)' % ('addr', 'routine', 'sum|own-mod|', 'own', 'model', 'calls'))
        for k, (res, own, mod, n) in rows:
            name = 'DMA' if k == 'dma' else names.get(k, '')
            print('%-8s %-24s %10d %10d %10d %6d' % (k if k == 'dma' else '%06X' % k, name, res, own, mod, n))


if __name__ == '__main__':
    main()
