#!/usr/bin/env python3
"""The cartridge's 68k code as C, for --slowdown exact (native/recomp.c runs it). Every instruction
the disassembly finds (tools/disasm/build.py, from the reset and the vertical interrupt's vectors,
the ported routines, the code tables and the jump tables) becomes C over the registers in R, its 68000 time charged as
it runs, so the frame's work takes the cartridge's time and the lag frames fall where they do.

A routine (an entry and what its branches reach without passing another entry) is a C function,
its instructions labels, a call runs the callee through rc_call, a jump out of the routine or a
return goes back to the dispatcher with R.pc. Made from the ROM, so it is written under build/
and never committed.

usage, gen.py ROM|none OUTDIR [--files N]
"""
import argparse, glob, os, re, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'disasm'))
import build  # noqa, E402
import m68k  # noqa, E402
from m68k import SEQ, BRANCH, COND, CALL, JUMP, RET, STOP  # noqa, E402

SIZE = {'b': 1, 'w': 2, 'l': 4}
MASK = {1: '0xFFu', 2: '0xFFFFu', 4: '0xFFFFFFFFu'}
MSB = {1: '0x80u', 2: '0x8000u', 4: '0x80000000u'}
# the time of an effective address (MC68000 User's Manual, table 8-1), bytes and words, longs
EA_BW = {'d': 0, 'a': 0, 'ind': 4, 'inc': 4, 'dec': 6, 'disp': 8, 'idx': 10, 'absw': 8, 'absl': 12, 'pcd': 8, 'pcx': 10, 'imm': 4}
EA_L = {'d': 0, 'a': 0, 'ind': 8, 'inc': 8, 'dec': 10, 'disp': 12, 'idx': 14, 'absw': 12, 'absl': 16, 'pcd': 12, 'pcx': 14, 'imm': 8}
# a move's destination (table 8-2 and 8-3 less the source's time, -(An) costs what (An) does)
MOVE_BW = {'d': 0, 'a': 0, 'ind': 4, 'inc': 4, 'dec': 4, 'disp': 8, 'idx': 10, 'absw': 8, 'absl': 12}
MOVE_L = {'d': 0, 'a': 0, 'ind': 8, 'inc': 8, 'dec': 8, 'disp': 12, 'idx': 14, 'absw': 12, 'absl': 16}
LEA = {'ind': 4, 'disp': 8, 'idx': 12, 'absw': 8, 'absl': 12, 'pcd': 8, 'pcx': 12}
PEA = {'ind': 12, 'disp': 16, 'idx': 20, 'absw': 16, 'absl': 20, 'pcd': 16, 'pcx': 20}
JMP = {'ind': 8, 'disp': 10, 'idx': 14, 'absw': 10, 'absl': 12, 'pcd': 10, 'pcx': 14}
JSR = {'ind': 16, 'disp': 18, 'idx': 22, 'absw': 18, 'absl': 20, 'pcd': 18, 'pcx': 22}
MOVEM_R = {'ind': 12, 'inc': 12, 'disp': 16, 'idx': 18, 'absw': 16, 'absl': 20, 'pcd': 16, 'pcx': 18}
MOVEM_W = {'ind': 8, 'dec': 8, 'disp': 12, 'idx': 14, 'absw': 12, 'absl': 16}
COND_C = {'t': '1', 'f': '0', 'hi': '(!R.c && !R.z)', 'ls': '(R.c || R.z)', 'cc': '!R.c', 'cs': 'R.c',
          'ne': '!R.z', 'eq': 'R.z', 'vc': '!R.v', 'vs': 'R.v', 'pl': '!R.n', 'mi': 'R.n',
          'ge': '(R.n == R.v)', 'lt': '(R.n != R.v)', 'gt': '(!R.z && R.n == R.v)', 'le': '(R.z || R.n != R.v)'}
BUSREQ = 0xA11100


def known_code():
    """addresses known to be code, the ported routines (their prototypes' addresses, src/*.h) and
    the places routines jump to through a register (names.txt's inner labels), which reach the
    code only computed jumps and calls reach"""
    out = set()
    for h in glob.glob(os.path.join(ROOT, 'src', '*.h')):
        for l in open(h):
            m = re.search(r'\);\s*/\*\s*\(?\$([0-9A-F]{6})', l)
            if m:
                out.add(int(m.group(1), 16))
    names = build.load_names(os.path.join(ROOT, 'tools', 'disasm', 'names.txt'))
    out.update(a for a, n in names.items() if n.startswith('.') and a < build.ROM_SIZE)
    return sorted(out)


def ea_time(o, s):
    return (EA_L if s == 4 else EA_BW)[o[0]]


def is_mem(o):
    return o[0] not in ('d', 'a', 'imm', 'q', 'sr', 'ccr', 'usp', 'list', 'lab')


class Gen:
    def __init__(self, rom, extra):
        self.rom = rom
        d = build.Disasm(rom, '/nonexistent')
        seeds = [self.rom32(4), self.rom32(0x78)] + known_code() + extra
        d.edges = [(0, s, 1, 1) for s in seeds]
        d.discover()
        self.insn = d.insn
        self.tables = d.tables
        self.entries = set(seeds)
        for i in self.insn.values():
            if i.flow == CALL and i.target is not None and i.target in self.insn:
                self.entries.add(i.target)
        for ts in self.tables.values():
            self.entries.update(t for t in ts if t in self.insn)
        self.entries.update(t for t in build.code_table_entries(rom) if t in self.insn)
        self.partition()

    def rom32(self, a):
        return int.from_bytes(self.rom[a:a + 4], 'big')

    def inner(self, i):
        """successors that stay in the routine"""
        out = []
        if i.flow in (SEQ, COND, CALL):
            out.append(i.addr + i.size)
        if i.flow in (BRANCH, COND) or (i.flow == JUMP and i.target is not None):
            out.append(i.target)
        return [a for a in out if a in self.insn]

    def partition(self):
        self.body = {}
        covered = set()

        def walk(e):
            seen, work = set(), [e]
            while work:
                a = work.pop()
                if a in seen:
                    continue
                seen.add(a)
                for s in self.inner(self.insn[a]):
                    if s not in self.entries or s == e:
                        work.append(s)
            self.body[e] = sorted(seen)
            covered.update(seen)
        for e in sorted(self.entries):
            walk(e)
        # code reached only through computed jumps, a routine of its own from its first instruction
        for a in sorted(self.insn):
            if a not in covered:
                self.entries.add(a)
                walk(a)
        self.owner = {}
        for e in sorted(self.body):
            for a in self.body[e]:
                if a == e or a not in self.owner:
                    self.owner[a] = e

    # ---- operands ---------------------------------------------------------------------------
    def xreg(self, x, xlong):
        r = 'R.r[%d]' % x
        return r if xlong else '(uint32_t)(int16_t)%s' % r

    def addr(self, o, s, out, name='ea'):
        """the address of a memory operand into `name` (its side effects done), returns name"""
        k = o[0]
        if k == 'ind':
            out.append('uint32_t %s = A(%d);' % (name, o[1]))
        elif k == 'inc':
            step = 2 if (s == 1 and o[1] == 7) else s
            out.append('uint32_t %s = A(%d); A(%d) += %d;' % (name, o[1], o[1], step))
        elif k == 'dec':
            step = 2 if (s == 1 and o[1] == 7) else s
            out.append('A(%d) -= %d; uint32_t %s = A(%d);' % (o[1], step, name, o[1]))
        elif k == 'disp':
            out.append('uint32_t %s = A(%d) + (uint32_t)%d;' % (name, o[1], o[2]))
        elif k == 'idx':
            out.append('uint32_t %s = A(%d) + (uint32_t)%d + %s;' % (name, o[1], o[2], self.xreg(o[3], o[4])))
        elif k in ('absw', 'absl', 'pcd'):
            out.append('uint32_t %s = 0x%Xu;' % (name, o[1] & 0xFFFFFFFF))
        elif k == 'pcx':
            out.append('uint32_t %s = 0x%Xu + %s;' % (name, o[1], self.xreg(o[2], o[3])))
        else:
            raise ValueError(k)
        return name

    def read(self, o, s, out, name='ea'):
        """an expression with the operand's value (zero-extended), the address made first"""
        k = o[0]
        if k == 'd':
            return '(R.r[%d] & %s)' % (o[1], MASK[s])
        if k == 'a':
            return '(R.r[%d] & %s)' % (8 + o[1], MASK[s])
        if k in ('imm', 'q'):
            return '0x%Xu' % (o[1] & 0xFFFFFFFF & int(MASK[s][:-1], 16))
        a = self.addr(o, s, out, name)
        out.append('uint32_t %s_v = RD%d(%s);' % (name, 8 * s, a))
        return '%s_v' % name

    def write(self, o, s, v, out, name='ea', made=False):
        """the operand set to v, the address made already if `made`"""
        k = o[0]
        if k == 'd':
            if s == 4:
                out.append('R.r[%d] = %s;' % (o[1], v))
            else:
                out.append('R.r[%d] = (R.r[%d] & ~%s) | ((%s) & %s);' % (o[1], o[1], MASK[s], v, MASK[s]))
            return
        if k == 'a':
            out.append('R.r[%d] = %s;' % (8 + o[1], v))
            return
        if not made:
            self.addr(o, s, out, name)
        out.append('WR%d(%s, %s);' % (8 * s, name, v))

    # ---- the instructions -----------------------------------------------------------------
    def emit_insn(self, i, out, here):
        """C for one instruction, returns (body lines, ends) where ends says the flow is handled"""
        m = i.mnem
        base, _, suf = m.partition('.')
        s = SIZE.get(suf, 0)
        ops = i.ops
        nxt = i.addr + i.size
        b = []
        pre = None       # cycles charged before the accesses (at the interrupt's latch point)
        cyc = None       # cycles charged after, an int or an expression
        ends = False

        def flags_nz(r, sz):
            b.append('R.n = ((%s) & %s) != 0; R.z = ((%s) & %s) == 0; R.v = 0; R.c = 0;' % (r, MSB[sz], r, MASK[sz]))

        if base == 'move' and ops[1][0] == 'ccr':
            v = self.read(ops[0], 2, b, 's')
            b.append('rc_set_ccr(%s);' % v)
            cyc = 12 + ea_time(ops[0], 2)
        elif base == 'move' and ops[1][0] == 'sr':
            v = self.read(ops[0], 2, b, 's')
            b.append('R.pc = 0x%X; rc_set_sr(%s);' % (nxt, v))
            cyc = 12 + ea_time(ops[0], 2)
            pre, cyc = cyc, 0
        elif base == 'move' and ops[0][0] == 'sr':
            self.write(ops[1], 2, 'rc_get_sr()', b)
            cyc = 6 if ops[1][0] == 'd' else 8 + ea_time(ops[1], 2)
        elif base == 'move' and 'usp' in (ops[0][0], ops[1][0]):
            if ops[0][0] == 'usp':
                b.append('A(%d) = R.usp;' % ops[1][1])
            else:
                b.append('R.usp = A(%d);' % ops[0][1])
            cyc = 4
        elif base == 'move':
            v = self.read(ops[0], s, b, 's')
            b.append('uint32_t v = %s;' % v)
            self.write(ops[1], s, 'v', b, 'd')
            flags_nz('v', s)
            cyc = 4 + ea_time(ops[0], s) + (MOVE_L if s == 4 else MOVE_BW)[ops[1][0]]
        elif base == 'movea':
            v = self.read(ops[0], s, b, 's')
            b.append('A(%d) = %s;' % (ops[1][1], v if s == 4 else '(uint32_t)(int16_t)%s' % v))
            cyc = 4 + ea_time(ops[0], s)
        elif base == 'moveq':
            b.append('R.r[%d] = 0x%Xu;' % (ops[1][1], ops[0][1] & 0xFFFFFFFF))
            flags_nz('R.r[%d]' % ops[1][1], 4)
            cyc = 4
        elif base == 'lea':
            a = self.addr(ops[0], 4, b)
            b.append('A(%d) = %s;' % (ops[1][1], a))
            cyc = LEA[ops[0][0]]
        elif base == 'pea':
            a = self.addr(ops[0], 4, b)
            b.append('A(7) -= 4; WR32(A(7), %s);' % a)
            cyc = PEA[ops[0][0]]
        elif base in ('clr', 'neg', 'negx', 'not', 'tst'):
            o = ops[0]
            if base == 'clr':
                self.write(o, s, '0', b)
                b.append('R.n = 0; R.z = 1; R.v = 0; R.c = 0;')
            else:
                v = self.read(o, s, b)
                if base == 'tst':
                    flags_nz(v, s)
                else:
                    expr = {'neg': 'rc_sub(%s, 0, %s, %s)', 'negx': 'rc_subx(%s, 0, %s, %s)',
                            'not': 'rc_logic(~%s & %s, %s)'}[base]
                    r = expr % ((v, MASK[s], MSB[s]))
                    b.append('uint32_t r = %s;' % r)
                    self.write(o, s, 'r', b, made=True)
            if base == 'tst':
                cyc = 4 + ea_time(o, s)
            elif o[0] == 'd':
                cyc = 6 if s == 4 else 4
            else:
                cyc = (12 if s == 4 else 8) + ea_time(o, s)
        elif base in ('add', 'sub', 'and', 'or', 'eor', 'cmp', 'addi', 'subi', 'andi', 'ori', 'eori', 'cmpi', 'addq', 'subq'):
            op = base.rstrip('iq') if base not in ('ori',) else 'or'
            src, dst = ops
            if dst[0] in ('ccr', 'sr'):
                fn = {'and': '&', 'or': '|', 'eor': '^'}[op]
                if dst[0] == 'ccr':
                    b.append('rc_set_ccr(rc_get_sr() %s 0x%Xu);' % (fn, src[1]))
                    cyc = 20
                else:
                    b.append('R.pc = 0x%X; rc_set_sr(rc_get_sr() %s 0x%Xu);' % (nxt, fn, src[1]))
                    pre, cyc = 20, 0
            elif dst[0] == 'a':          # addq / subq to An, the whole register, no flags
                b.append('A(%d) %s= %du;' % (dst[1], '+' if op == 'add' else '-', src[1]))
                cyc = 8
            else:
                sv = self.read(src, s, b, 's')
                b.append('uint32_t sv = %s;' % sv)
                dv = self.read(dst, s, b, 'd')
                fn = {'add': 'rc_add(sv, %s, %s, %s)', 'sub': 'rc_sub(sv, %s, %s, %s)',
                      'cmp': 'rc_sub(sv, %s, %s, %s)',
                      'and': 'rc_logic(sv & %s, %s, %s)', 'or': 'rc_logic(sv | %s, %s, %s)',
                      'eor': 'rc_logic(sv ^ %s, %s, %s)'}[op]
                if op == 'cmp':
                    b.append('rc_cmp(sv, %s, %s, %s);' % (dv, MASK[s], MSB[s]))
                elif op in ('and', 'or', 'eor'):
                    sym = {'and': '&', 'or': '|', 'eor': '^'}[op]
                    b.append('uint32_t r = rc_logic(sv %s %s, %s);' % (sym, dv, MSB[s]))
                else:
                    b.append('uint32_t r = %s;' % (fn % (dv, MASK[s], MSB[s])))
                if op != 'cmp':
                    self.write(dst, s, 'r', b, 'd', made=True)
                imm = base.endswith('i') or base in ('ori',)
                quick = base.endswith('q')
                if quick:
                    cyc = (8 if s == 4 else 4) if dst[0] == 'd' else (12 if s == 4 else 8) + ea_time(dst, s)
                elif imm:
                    if dst[0] == 'd':
                        cyc = 8 if s != 4 else (14 if op == 'cmp' else 16)
                    elif op == 'cmp':
                        cyc = (12 if s == 4 else 8) + ea_time(dst, s)
                    else:
                        cyc = (20 if s == 4 else 12) + ea_time(dst, s)
                elif dst[0] == 'd':
                    if op == 'eor':
                        cyc = 8 if s == 4 else 4
                    elif s == 4:
                        cyc = (6 if op == 'cmp' or src[0] not in ('d', 'a', 'imm') else 8) + ea_time(src, s)
                    else:
                        cyc = 4 + ea_time(src, s)
                else:
                    cyc = (12 if s == 4 else 8) + ea_time(dst, s)
        elif base in ('adda', 'suba', 'cmpa'):
            sv = self.read(ops[0], s, b, 's')
            if s == 2:
                sv = '(uint32_t)(int16_t)%s' % sv
            an = ops[1][1]
            if base == 'cmpa':
                b.append('rc_cmp(%s, A(%d), 0xFFFFFFFFu, 0x80000000u);' % (sv, an))
                cyc = 6 + ea_time(ops[0], s)
            else:
                b.append('A(%d) %s= %s;' % (an, '+' if base == 'adda' else '-', sv))
                if s == 2:
                    cyc = 8 + ea_time(ops[0], s)
                else:
                    cyc = (8 if ops[0][0] in ('d', 'a', 'imm') else 6) + ea_time(ops[0], s)
        elif base in ('addx', 'subx'):
            if ops[0][0] == 'd':
                b.append('uint32_t r = rc_%s(R.r[%d] & %s, R.r[%d] & %s, %s, %s);' % (base, ops[0][1], MASK[s], ops[1][1], MASK[s], MASK[s], MSB[s]))
                self.write(ops[1], s, 'r', b)
                cyc = 8 if s == 4 else 4
            else:
                sv = self.read(ops[0], s, b, 's')
                dv = self.read(ops[1], s, b, 'd')
                b.append('uint32_t r = rc_%s(%s, %s, %s, %s);' % (base, sv, dv, MASK[s], MSB[s]))
                self.write(ops[1], s, 'r', b, 'd', made=True)
                cyc = 30 if s == 4 else 18
        elif base in ('abcd', 'sbcd'):
            sv = self.read(ops[0], 1, b, 's')
            dv = self.read(ops[1], 1, b, 'd')
            b.append('uint32_t r = rc_%s(%s, %s);' % (base, sv, dv))
            self.write(ops[1], 1, 'r', b, 'd', made=ops[1][0] != 'd')
            cyc = 6 if ops[0][0] == 'd' else 18
        elif base in ('mulu', 'muls'):
            sv = self.read(ops[0], 2, b, 's')
            dn = ops[1][1]
            b.append('uint32_t sv = %s;' % sv)
            if base == 'mulu':
                b.append('R.r[%d] = (R.r[%d] & 0xFFFFu) * sv;' % (dn, dn))
            else:
                b.append('R.r[%d] = (uint32_t)((int32_t)(int16_t)R.r[%d] * (int32_t)(int16_t)sv);' % (dn, dn))
            flags_nz('R.r[%d]' % dn, 4)
            pre = ea_time(ops[0], 2)
            cyc = 'rc_%s_cycles(sv)' % base
        elif base in ('divu', 'divs'):
            sv = self.read(ops[0], 2, b, 's')
            b.append('R.pc = 0x%X;' % i.addr)
            b.append('uint32_t c = rc_%s(%d, %s);' % (base, ops[1][1], sv))
            pre = ea_time(ops[0], 2)
            cyc = 'c'
        elif base == 'ext':
            dn = ops[0][1]
            if s == 2:
                b.append('R.r[%d] = (R.r[%d] & 0xFFFF0000u) | (uint16_t)(int16_t)(int8_t)R.r[%d];' % (dn, dn, dn))
            else:
                b.append('R.r[%d] = (uint32_t)(int32_t)(int16_t)R.r[%d];' % (dn, dn))
            flags_nz('R.r[%d]' % dn, s)
            cyc = 4
        elif base == 'swap':
            dn = ops[0][1]
            b.append('R.r[%d] = R.r[%d] << 16 | R.r[%d] >> 16;' % (dn, dn, dn))
            flags_nz('R.r[%d]' % dn, 4)
            cyc = 4
        elif base == 'exg':
            x = (ops[0][1] if ops[0][0] == 'd' else 8 + ops[0][1])
            y = (ops[1][1] if ops[1][0] == 'd' else 8 + ops[1][1])
            b.append('uint32_t t = R.r[%d]; R.r[%d] = R.r[%d]; R.r[%d] = t;' % (x, x, y, y))
            cyc = 6
        elif base[:-1] in ('as', 'ls', 'rox', 'ro') and base[-1] in 'lr':
            kind = 'RC_' + base.upper()
            if len(ops) == 1:          # memory, one place
                v = self.read(ops[0], 2, b)
                b.append('uint32_t r = rc_shift(%s, %s, 1, 0xFFFFu, 0x8000u);' % (kind, v))
                self.write(ops[0], 2, 'r', b, made=True)
                cyc = 8 + ea_time(ops[0], 2)
            else:
                cnt = '%du' % ops[0][1] if ops[0][0] == 'q' else '(R.r[%d] & 63)' % ops[0][1]
                dn = ops[1][1]
                b.append('uint32_t n = %s;' % cnt)
                b.append('uint32_t r = rc_shift(%s, R.r[%d] & %s, n, %s, %s);' % (kind, dn, MASK[s], MASK[s], MSB[s]))
                self.write(ops[1], s, 'r', b)
                cyc = '%d + 2 * n' % (8 if s == 4 else 6)
        elif base in ('btst', 'bchg', 'bclr', 'bset'):
            src, dst = ops
            reg = dst[0] == 'd'
            bits = 31 if reg else 7
            bn = '%du' % (src[1] & bits) if src[0] == 'q' else '(R.r[%d] & %d)' % (src[1], bits)
            b.append('uint32_t bn = %s;' % bn)
            special = dst[0] == 'absl' and (dst[1] & 0xFFFFFF) == BUSREQ and src == ('q', 0)
            if special and base in ('bset', 'bclr'):
                b.append('R.z = !z80_busreq_%s();' % base)
            else:
                if reg:
                    v = 'R.r[%d]' % dst[1]
                else:
                    v = self.read(dst, 1, b)
                b.append('uint32_t v = %s;' % v)
                b.append('R.z = !((v >> bn) & 1);')
                if base != 'btst':
                    e = {'bchg': 'v ^ (1u << bn)', 'bclr': 'v & ~(1u << bn)', 'bset': 'v | (1u << bn)'}[base]
                    if reg:
                        b.append('R.r[%d] = %s;' % (dst[1], e))
                    else:
                        b.append('WR8(ea, %s);' % e)
            imm = src[0] == 'q'
            if reg:
                if base == 'btst':
                    cyc = 10 if imm else 6
                else:
                    c0 = {'bchg': 6, 'bset': 6, 'bclr': 8}[base] + (4 if imm else 0)
                    cyc = '%d + (bn > 15 ? 2 : 0)' % c0
            else:
                cyc = (4 if base == 'btst' else 8) + (4 if imm else 0) + ea_time(dst, 1)
        elif base[0] == 's' and base[1:] in COND_C and len(ops) == 1:
            c = COND_C[base[1:]]
            b.append('uint32_t t = %s;' % c)
            if ops[0][0] == 'd':
                self.write(ops[0], 1, 't ? 0xFFu : 0u', b)
                cyc = 't ? 6 : 4'
            else:
                self.write(ops[0], 1, 't ? 0xFFu : 0u', b)
                cyc = 8 + ea_time(ops[0], 1)
        elif base == 'nop':
            cyc = 4
        elif base in ('bra', 'bsr') or (base[0] == 'b' and base[1:] in COND_C):
            t = i.target
            if base == 'bsr':
                b.append('A(7) -= 4; WR32(A(7), 0x%Xu);' % nxt)
                b.append('CY(18);')
                b.append(self.call_static(t, nxt))
                cyc = 0
            elif base == 'bra':
                b.append('CY(10);')
                b.append(self.jump(t, here))
                ends = True
                cyc = 0
            else:
                b.append('if (%s) { CY(10); %s }' % (COND_C[base[1:]], self.jump(t, here)))
                cyc = 8 if suf == 's' else 12
        elif base.startswith('db'):
            c = COND_C[base[2:]]
            dn = ops[0][1]
            b.append('if (%s) CY(12); else { uint32_t c = (R.r[%d] - 1) & 0xFFFFu; R.r[%d] = (R.r[%d] & 0xFFFF0000u) | c;'
                     ' if (c != 0xFFFFu) { CY(10); %s } CY(14); }' % (c, dn, dn, dn, self.jump(i.target, here)))
            cyc = 0
        elif base in ('jmp', 'jsr'):
            o = ops[0]
            a = self.addr(o, 4, b, 't')
            if base == 'jmp':
                b.append('CY(%d);' % JMP[o[0]])
                if i.target is not None and i.target in self.insn:
                    b.append(self.jump(i.target, here))
                else:
                    b.append('R.pc = %s & 0xFFFFFFu; return;' % a)
                ends = True
            else:
                b.append('A(7) -= 4; WR32(A(7), 0x%Xu);' % nxt)
                b.append('CY(%d);' % JSR[o[0]])
                if i.target is not None and i.target in self.insn:
                    b.append(self.call_static(i.target, nxt))
                else:
                    b.append('if (!rc_call(rc_lookup(%s & 0xFFFFFFu), %s & 0xFFFFFFu, 0x%Xu)) return;' % (a, a, nxt))
            cyc = 0
        elif base == 'rts':
            b.append('R.pc = RD32(A(7)) & 0xFFFFFFu; A(7) += 4; CY(16); return;')
            ends, cyc = True, 0
        elif base == 'rte':
            b.append('uint32_t sr = RD16(A(7)); R.pc = RD32(A(7) + 2) & 0xFFFFFFu; A(7) += 6; CY(20); rc_set_sr(sr); return;')
            ends, cyc = True, 0
        elif base == 'rtr':
            b.append('rc_set_ccr(RD16(A(7))); R.pc = RD32(A(7) + 2) & 0xFFFFFFu; A(7) += 6; CY(20); return;')
            ends, cyc = True, 0
        elif base == 'movem':
            if ops[0][0] == 'list':          # registers to memory
                mask, predec = ops[0][1], ops[0][2]
                n = bin(mask).count('1')
                o = ops[1]
                if predec:
                    b.append('uint32_t ea = A(%d);' % o[1])
                    for k in range(16):        # bit 0 is a7, stored highest first
                        if mask >> k & 1:
                            b.append('ea -= %d; WR%d(ea, R.r[%d]);' % (s, 8 * s, 15 - k))
                    b.append('A(%d) = ea;' % o[1])
                else:
                    self.addr(o, s, b)
                    for k in range(16):
                        if mask >> k & 1:
                            b.append('WR%d(ea, R.r[%d]); ea += %d;' % (8 * s, k, s))
                pre = MOVEM_W[o[0]]
                cyc = (8 if s == 4 else 4) * n
            else:
                mask = ops[1][1]
                n = bin(mask).count('1')
                o = ops[0]
                if o[0] == 'inc':
                    b.append('uint32_t ea = A(%d);' % o[1])
                else:
                    self.addr(o, s, b)
                for k in range(16):
                    if mask >> k & 1:
                        rd = 'RD32(ea)' if s == 4 else '(uint32_t)(int16_t)RD16(ea)'
                        b.append('R.r[%d] = %s; ea += %d;' % (k, rd, s))
                if o[0] == 'inc':
                    b.append('A(%d) = ea;' % o[1])
                pre = MOVEM_R[o[0]]
                cyc = (8 if s == 4 else 4) * n
        elif base == 'link':
            an = ops[0][1]
            b.append('A(7) -= 4; WR32(A(7), A(%d)); A(%d) = A(7); A(7) += (uint32_t)%d;' % (an, an, m68k.s16(ops[1][1])))
            cyc = 16
        elif base == 'unlk':
            an = ops[0][1]
            b.append('A(7) = A(%d); A(%d) = RD32(A(7)); A(7) += 4;' % (an, an))
            cyc = 12
        elif base == 'tas':
            v = self.read(ops[0], 1, b)
            flags_nz(v, 1)
            if ops[0][0] == 'd':
                b.append('R.r[%d] |= 0x80u;' % ops[0][1])
                cyc = 4
            else:
                cyc = 14 + ea_time(ops[0], 1)      # (the Mega Drive's bus takes no write back)
        elif base == 'cmpm':
            sv = self.read(ops[0], s, b, 's')
            dv = self.read(ops[1], s, b, 'd')
            b.append('rc_cmp(%s, %s, %s, %s);' % (sv, dv, MASK[s], MSB[s]))
            cyc = 20 if s == 4 else 12
        else:
            b.append('rc_bad(0x%X);' % i.addr)
            ends, cyc = True, 0
        mem = any(is_mem(o) for o in ops) and base not in ('lea', 'jmp', 'jsr', 'pea')
        return b, pre, cyc, ends, mem

    def jump(self, t, here):
        if t in self.cur:
            return 'goto L_%X;' % t
        return 'R.pc = 0x%X; return;' % t

    def call_static(self, t, ret):
        return 'if (!rc_call(f_%X, 0x%X, 0x%X)) return;' % (t, t, ret)

    def function(self, e):
        body = self.body[e]
        self.cur = set(body)
        out = ['void f_%X(void)' % e, '{']
        if len(body) > 1:
            # the entry falls through only when it is the lowest address
            out.append('    if (R.pc != 0x%X) switch (R.pc) {' % e if body[0] == e else '    switch (R.pc) {')
            for a in body:
                if a != e or body[0] != e:
                    out.append('    case 0x%X: goto L_%X;' % (a, a))
            out.append('    default: rc_miss(R.pc, 0x%X);' % e)
            out.append('    }')
        for k, a in enumerate(body):
            i = self.insn[a]
            b, pre, cyc, ends, mem = self.emit_insn(i, out, a)
            out.append('L_%X: IS(0x%X); {   /* %s */' % (a, a, m68k.render(i, lambda x, h: '$%X' % x) if not i.raw else i.mnem))
            if pre is None and mem and isinstance(cyc, int):
                # the interrupt's latch point, before the last write (or after the read), BlastEm's
                pre = max(0, cyc - 8)
                cyc -= pre
            if pre:
                out.append('    CY(%d);' % pre)
            if mem or pre is not None:
                out.append('    ML();')
            out.extend('    ' + l for l in b)
            if cyc not in (0, None):
                out.append('    CY(%s);' % cyc)
            out.append('    }')
            if not ends and i.flow != STOP:
                n = a + i.size
                if k + 1 < len(body) and body[k + 1] == n:
                    pass
                elif n in self.cur:
                    out.append('    goto L_%X;' % n)
                else:
                    out.append('    R.pc = 0x%X; return;' % n)
            elif i.flow == STOP:
                out.append('    rc_bad(0x%X);' % a)
        out.append('}')
        return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('rom', help='the ROM, or --none for a build without the code')
    ap.add_argument('out')
    ap.add_argument('--files', type=int, default=16)
    ap.add_argument('--entries', default=os.path.join(os.path.dirname(__file__), 'entries.txt'))
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    for f in os.listdir(a.out):
        if f.endswith(('.c', '.h', '.o', '.a')):
            os.remove(os.path.join(a.out, f))
    if a.rom == 'none':                  # no ROM, no code, --slowdown exact says so (recomp.c)
        open(os.path.join(a.out, 'table.c'), 'w').write('#include "recomp.h"\nconst RcEntry rc_table[] = { { 0, 0 } };\nconst unsigned rc_table_n = 0;\n')
        return
    rom = open(a.rom, 'rb').read()
    extra = []
    if os.path.exists(a.entries):
        for l in open(a.entries):
            w = l.split('#', 1)[0].split()
            if w:
                extra.append(int(w[0], 16))
    g = Gen(rom, extra)
    es = sorted(g.body)
    decl = ['#include "recomp.h"'] + ['void f_%X(void);' % e for e in es]
    open(os.path.join(a.out, 'fns.h'), 'w').write('\n'.join(decl) + '\n')
    chunks = [es[k::a.files] for k in range(a.files)]
    for n, part in enumerate(chunks):
        lines = ['/* generated by tools/recomp/gen.py from the ROM, not to be committed */', '#include "fns.h"']
        for e in part:
            lines += g.function(e)
        open(os.path.join(a.out, 'code%02d.c' % n), 'w').write('\n'.join(lines) + '\n')
    tab = ['#include "fns.h"', 'const RcEntry rc_table[] = {']
    tab += ['    { 0x%X, f_%X },' % (ad, g.owner[ad]) for ad in sorted(g.owner)]
    tab += ['};', 'const unsigned rc_table_n = %d;' % len(g.owner)]
    open(os.path.join(a.out, 'table.c'), 'w').write('\n'.join(tab) + '\n')
    print('%d instructions, %d routines' % (len(g.insn), len(es)))


if __name__ == '__main__':
    main()
