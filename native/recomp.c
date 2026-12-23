/* --slowdown exact, the cartridge's own code run as C (tools/recomp/gen.py writes it into
 * build/recomp/ from the ROM), each instruction's 68000 time charged as it runs, the vertical
 * interrupt taken between instructions where BlastEm takes it. The hardware is the native game's
 * (hal_native.c), the H-interrupt's handlers stay the C port's (src/hint.c). */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include "recomp.h"
#include "native.h"

Rc68k R;
int rc_irq;
static jmp_buf top;              /* back to the dispatcher's loop, the 68k's stack changed under the host's */

RcFn rc_lookup(uint32_t pc)
{
    unsigned lo = 0, hi = rc_table_n;
    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;
        if (rc_table[mid].addr < pc) lo = mid + 1; else hi = mid;
    }
    if (lo == rc_table_n || rc_table[lo].addr != pc) {
        fprintf(stderr, "recomp: no code at $%06X (tools/recomp/entries.txt)\n", (unsigned)pc);
        exit(3);
    }
    return rc_table[lo].fn;
}

/* a call, run until the callee's return takes its frame off the stack. 0 when it returned
 * elsewhere (the stack popped further, or a return address changed), the caller then goes back
 * to its dispatcher at R.pc */
int rc_call(RcFn fn, uint32_t target, uint32_t ret)
{
    uint32_t sp = A(7);
    R.pc = target;
    fn();
    while (A(7) <= sp) rc_lookup(R.pc)();
    return R.pc == ret && A(7) == sp + 4;
}

_Noreturn void rc_miss(uint32_t pc, uint32_t fn)
{
    fprintf(stderr, "recomp: $%06X entered in the routine at $%06X, not one of its instructions\n", (unsigned)pc, (unsigned)fn);
    exit(3);
}

_Noreturn void rc_bad(uint32_t pc)
{
    fprintf(stderr, "recomp: $%06X, an instruction the generator does not translate\n", (unsigned)pc);
    exit(3);
}

uint32_t rc_get_sr(void)
{
    return (cpu_get_sr() & 0xFF00u) | (uint32_t)R.x << 4 | (uint32_t)R.n << 3 | (uint32_t)R.z << 2 | (uint32_t)R.v << 1 | R.c;
}
void rc_set_ccr(uint32_t v)
{
    R.x = v >> 4 & 1; R.n = v >> 3 & 1; R.z = v >> 2 & 1; R.v = v >> 1 & 1; R.c = v & 1;
}
void rc_set_sr(uint32_t v)
{
    rc_set_ccr(v);
    cpu_set_sr((uint16_t)(v & 0xFF00u));
}

/* divu and divs, the quotient's time bit by bit as BlastEm counts it (m68k_core_x86.c, divu and
 * divs), returned. Division by zero is not in the game */
uint32_t rc_divu(int dn, uint32_t src)
{
    uint32_t dividend = R.r[dn], divisor = src << 16;
    R.c = 0;
    if (!src) rc_bad(R.pc);
    if (dividend >= divisor) { R.v = 1; R.n = 1; R.z = 0; return 10; }
    uint32_t q = 0, bit = 0, force = 0, c = 6;
    for (int i = 0; i < 16; i++) {
        force = dividend >> 31;
        q = (q << 1 | bit) & 0xFFFF;
        dividend <<= 1;
        if (force || dividend >= divisor) { dividend -= divisor; c += force ? 4 : 6; bit = 1; }
        else { bit = 0; c += 8; }
    }
    c += force ? 6 : bit ? 4 : 2;
    q = (q << 1 | bit) & 0xFFFF;
    R.r[dn] = (dividend & 0xFFFF0000u) | q;
    R.v = 0; R.n = (q & 0x8000) != 0; R.z = q == 0;
    return c;
}
uint32_t rc_divs(int dn, uint32_t src)
{
    uint32_t divisor = (uint32_t)(int32_t)(int16_t)src << 16, orig_divisor = divisor;
    uint32_t dividend = R.r[dn], orig_dividend = dividend;
    R.c = 0;
    if (!src) rc_bad(R.pc);
    if (divisor & 0x80000000u) divisor = 0 - divisor;
    uint32_t c = 12;
    if (dividend & 0x80000000u) { dividend = 0 - dividend; c += 2; }
    if (divisor <= dividend) { R.v = 1; R.n = 1; R.z = 0; return c + 4; }
    uint32_t q = 0, bit = 0;
    for (int i = 0; i < 15; i++) {
        q = (q << 1 | bit) & 0xFFFF;
        dividend <<= 1;
        if (dividend >= divisor) { dividend -= divisor; c += 6; bit = 1; }
        else { bit = 0; c += 8; }
    }
    q = (q << 1 | bit) & 0xFFFF;
    dividend <<= 1;
    if (dividend >= divisor) { dividend -= divisor; q = (q << 1 | 1) & 0xFFFF; }
    else q = (q << 1) & 0xFFFF;
    c += 4;
    R.v = 0;
    if (orig_divisor & 0x80000000u) {
        c += 16;
        if (orig_dividend & 0x80000000u) {
            if (q & 0x8000) { R.v = 1; R.n = 1; R.z = 0; return c; }
            dividend = 0 - dividend;
        } else {
            q = (0 - q) & 0xFFFF;
            if (q && !(q & 0x8000)) R.v = 1;
        }
    } else if (orig_dividend & 0x80000000u) {
        c += 18;
        q = (0 - q) & 0xFFFF;
        if (q && !(q & 0x8000)) R.v = 1;
        else dividend = 0 - dividend;
    } else {
        c += 14;
        if (q & 0x8000) R.v = 1;
    }
    if (R.v) { R.n = 1; R.z = 0; return c; }
    R.n = (q & 0x8000) != 0;
    R.z = q == 0;
    R.r[dn] = (dividend & 0xFFFF0000u) | q;
    return c;
}

/* the I/O areas, as the C port reaches them (hal.h), an access to the Z80's a cycle longer
 * (BlastEm's z80 area wait state) */
uint32_t rc_io_rd(uint32_t a, int size)
{
    if ((a & 0xFF0000u) == 0xA00000u) {
        cpu_charge_insn(1);
        uint32_t v = (a & 0x7FFF) < 0x4000 ? z80_ram_read8((uint16_t)(a & 0x1FFF))
                   : (a & 0x7FFF) < 0x6000 ? ym_read8((uint16_t)(a & 3)) : 0xFF;
        return size == 1 ? v : size == 2 ? v << 8 | v : (v << 8 | v) * 0x10001u;
    }
    if (a >= 0xA10000u && a < 0xA10020u) return size == 1 ? io_read8(a) : size == 2 ? io_read16(a) : io_read32(a);
    if ((a & ~1u) == 0xA11100u) { uint32_t v = z80_busack(); return size == 1 ? v : v << 8; }
    if (a >= 0xC00000u && a < 0xC00020u) {
        uint32_t p = a & 0x1F;
        if (p < 4) return size == 4 ? (uint32_t)vdp_read() << 16 | vdp_read() : vdp_read();
        if (p < 8) {
            uint32_t st = vdp_status();
            return size == 1 ? (a & 1 ? st & 0xFF : st >> 8) : size == 4 ? st << 16 | st : st;
        }
    }
    fprintf(stderr, "recomp: a read of $%06X (size %d) at $%06X\n", (unsigned)a, size, (unsigned)R.pc);
    return 0;
}

void rc_io_wr(uint32_t a, uint32_t v, int size)
{
    if ((a & 0xFF0000u) == 0xA00000u) {
        cpu_charge_insn(1);
        uint16_t off = (uint16_t)(a & 0x7FFF);
        if (size == 4 && off < 0x4000) { z80_ram_write32((uint16_t)(off & 0x1FFF), v); return; }
        uint8_t b = (uint8_t)(size == 1 ? v : v >> (size == 2 ? 8 : 24));
        if (off < 0x4000) z80_ram_write8((uint16_t)(off & 0x1FFF), b);
        else if (off < 0x6000) ym_write8((uint16_t)(off & 3), b);
        return;
    }
    if (a >= 0xA10000u && a < 0xA10020u) { io_write8(a, (uint8_t)v); return; }
    if ((a & ~1u) == 0xA11100u) { z80_busreq((uint16_t)(size == 1 ? v << 8 : v)); return; }
    if ((a & ~1u) == 0xA11200u) { z80_reset((uint16_t)(size == 1 ? v << 8 : v)); return; }
    if (a == 0xA14000u) { tmss_write(v); return; }
    if (a >= 0xC00000u && a < 0xC00020u) {
        uint32_t p = a & 0x1F;
        if (p < 4) {
            cpu_vdp_wait(size == 4 ? 2 : 1);
            if (size == 4) vdp_data32(v); else vdp_data((uint16_t)(size == 1 ? v * 0x101u : v));
            return;
        }
        if (p < 8) {
            if (size == 4) vdp_ctrl(v); else vdp_ctrl16((uint16_t)(size == 1 ? v * 0x101u : v));
            return;
        }
        if (p >= 0x10 && p < 0x18) { psg_write((uint8_t)v); return; }
    }
    fprintf(stderr, "recomp: a write of $%06X (size %d) at $%06X\n", (unsigned)a, size, (unsigned)R.pc);
}

/* the vertical interrupt as BlastEm takes it, 6 cycles, the status register stacked, the
 * acknowledge (4, then the 6800 cycle's 5 to 14 master clocks, genesis.c m68k_int_ack), 4 idle, the return
 * address stacked, the vector read and the prefetch, then the handler to its rte */
static void irq_take(uint32_t pc)
{
    rc_irq = 0;
    uint32_t sr = rc_get_sr();
    if (!native_rc_vblank_enter()) return;               /* (masked meanwhile, held for the mask's drop) */
    cpu_charge_insn(14);
    cpu_charge_mclk(5 + native_rc_cycle() % 10);
    A(7) -= 6;
    WR16(A(7), sr);
    WR32(A(7) + 2, pc);
    cpu_charge_insn(30);
    uint32_t sp = A(7);
    R.pc = rom32(0x78) & 0xFFFFFFu;
    while (A(7) <= sp) rc_lookup(R.pc)();
    if (R.pc != pc || A(7) != sp + 6) longjmp(top, 1);
}

/* ALIENSOLDIER_MARK_FNS=ADDR,... (hex), a timing mark (cpu_mark) as each of these instructions
 * starts, as BlastEm's hooks stop there (tools/slowdown/routinetime.py) */
int rc_marking;
static uint8_t marks[0x400000 / 16];         /* a bit an instruction address */
static void marks_read(void)
{
    const char *e = getenv("ALIENSOLDIER_MARK_FNS");
    for (char *end; e && *e; e = *end ? end + 1 : end) {
        uint32_t a = (uint32_t)strtoul(e, &end, 16) & 0x3FFFFEu;
        if (end == e) break;
        marks[a >> 4] |= (uint8_t)(1u << (a >> 1 & 7));
    }
    uint32_t v = rom32(0x78) & 0x3FFFFEu;                 /* (the vertical blank's handler, as BlastEm's hooks always have it) */
    marks[v >> 4] |= (uint8_t)(1u << (v >> 1 & 7));
    rc_marking = getenv("ALIENSOLDIER_MARKS") != NULL;
}

void rc_at(uint32_t pc)
{
    if (rc_irq == 1) rc_irq = 2;
    else if (rc_irq == 2) irq_take(pc);
    if (rc_marking && pc < 0x400000u && marks[pc >> 4] >> (pc >> 1 & 7) & 1) cpu_mark(pc);
}

void rc_run(void)
{
    if (!rc_table_n) { fprintf(stderr, "--slowdown exact, this build has none of the ROM's code (build with the ROM)\n"); exit(2); }
    R = (Rc68k){ 0 };
    rc_irq = 0;
    A(7) = rom32(0);
    R.pc = rom32(4) & 0xFFFFFFu;
    marks_read();
    setjmp(top);
    for (;;) rc_lookup(R.pc)();
}
