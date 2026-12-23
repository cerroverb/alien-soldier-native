/* What the cartridge's code as C (tools/recomp/gen.py, build/recomp/) is written in terms of, the
 * 68k's registers, its memory, its flags, its times (native/recomp.c runs it, --slowdown exact) */
#pragma once
#include <stdint.h>
#include "mem.h"
#include "hal.h"

typedef struct { uint32_t r[16]; uint32_t pc, usp; uint8_t x, n, z, v, c; } Rc68k;   /* r, d0-d7 then a0-a7 */
extern Rc68k R;
typedef void (*RcFn)(void);
typedef struct { uint32_t addr; RcFn fn; } RcEntry;
extern const RcEntry rc_table[];
extern const unsigned rc_table_n;
#define A(n) R.r[8 + (n)]

/* the vertical interrupt, 1 once its time has come, 2 latched, taken as the next instruction
 * starts (BlastEm's, an instruction's latch point, then one instruction's latency) */
extern int rc_irq, rc_marking;
void rc_at(uint32_t pc);
#define IS(at) do { R.pc = (at); if (rc_irq | rc_marking) rc_at(at); } while (0)
#define ML() do { if (rc_irq == 1) rc_irq = 2; } while (0)
#define CY(n) cpu_charge_insn(n)

RcFn rc_lookup(uint32_t pc);
int rc_call(RcFn fn, uint32_t target, uint32_t ret);
_Noreturn void rc_miss(uint32_t pc, uint32_t fn);
_Noreturn void rc_bad(uint32_t pc);
uint32_t rc_get_sr(void);
void rc_set_sr(uint32_t v);
void rc_set_ccr(uint32_t v);
uint32_t rc_divu(int dn, uint32_t src);
uint32_t rc_divs(int dn, uint32_t src);

/* the I/O areas (anything not work RAM or the cartridge), size 1, 2 or 4 */
uint32_t rc_io_rd(uint32_t a, int size);
void rc_io_wr(uint32_t a, uint32_t v, int size);

static inline uint32_t RD8(uint32_t a)
{
    a &= 0xFFFFFFu;
    if (a >= 0xE00000u) return ram[a & 0xFFFFu];
    if (a < 0x400000u) return rom8(a);
    return rc_io_rd(a, 1);
}
static inline uint32_t RD16(uint32_t a)
{
    a &= 0xFFFFFFu;
    if (a >= 0xE00000u) return rd16((uint16_t)a);
    if (a < 0x400000u) return rom16(a);
    return rc_io_rd(a, 2);
}
static inline uint32_t RD32(uint32_t a)
{
    a &= 0xFFFFFFu;
    if (a >= 0xE00000u) return rd32((uint16_t)a);
    if (a < 0x400000u) return rom32(a);
    return rc_io_rd(a, 4);
}
static inline void WR8(uint32_t a, uint32_t v)
{
    a &= 0xFFFFFFu;
    if (a >= 0xE00000u) ram[a & 0xFFFFu] = (uint8_t)v;
    else if (a >= 0x400000u) rc_io_wr(a, v & 0xFFu, 1);
}
static inline void WR16(uint32_t a, uint32_t v)
{
    a &= 0xFFFFFFu;
    if (a >= 0xE00000u) wr16((uint16_t)a, (uint16_t)v);
    else if (a >= 0x400000u) rc_io_wr(a, v & 0xFFFFu, 2);
}
static inline void WR32(uint32_t a, uint32_t v)
{
    a &= 0xFFFFFFu;
    if (a >= 0xE00000u) wr32((uint16_t)a, v);
    else if (a >= 0x400000u) rc_io_wr(a, v, 4);
}

/* the flags, m the size's mask, h its sign bit */
static inline uint32_t rc_add(uint32_t s, uint32_t d, uint32_t m, uint32_t h)
{
    uint32_t r = (d + s) & m;
    R.c = R.x = (((s & d) | (~r & (s | d))) & h) != 0;
    R.v = ((s ^ r) & (d ^ r) & h) != 0;
    R.z = r == 0;
    R.n = (r & h) != 0;
    return r;
}
static inline uint32_t rc_sub(uint32_t s, uint32_t d, uint32_t m, uint32_t h)
{
    uint32_t r = (d - s) & m;
    R.c = R.x = (((s & ~d) | (r & ~d) | (s & r)) & h) != 0;
    R.v = ((s ^ d) & (r ^ d) & h) != 0;
    R.z = r == 0;
    R.n = (r & h) != 0;
    return r;
}
static inline void rc_cmp(uint32_t s, uint32_t d, uint32_t m, uint32_t h)
{
    uint32_t r = (d - s) & m;
    R.c = (((s & ~d) | (r & ~d) | (s & r)) & h) != 0;
    R.v = ((s ^ d) & (r ^ d) & h) != 0;
    R.z = r == 0;
    R.n = (r & h) != 0;
}
static inline uint32_t rc_addx(uint32_t s, uint32_t d, uint32_t m, uint32_t h)
{
    uint32_t r = (d + s + R.x) & m;
    R.c = R.x = (((s & d) | (~r & (s | d))) & h) != 0;
    R.v = ((s ^ r) & (d ^ r) & h) != 0;
    if (r) R.z = 0;
    R.n = (r & h) != 0;
    return r;
}
static inline uint32_t rc_subx(uint32_t s, uint32_t d, uint32_t m, uint32_t h)
{
    uint32_t r = (d - s - R.x) & m;
    R.c = R.x = (((s & ~d) | (r & ~d) | (s & r)) & h) != 0;
    R.v = ((s ^ d) & (r ^ d) & h) != 0;
    if (r) R.z = 0;
    R.n = (r & h) != 0;
    return r;
}
static inline uint32_t rc_logic(uint32_t r, uint32_t h)
{
    R.n = (r & h) != 0;
    R.z = r == 0;
    R.v = R.c = 0;
    return r;
}
/* abcd and sbcd as Musashi has them (N and V undefined on the 68000) */
static inline uint32_t rc_abcd(uint32_t s, uint32_t d)
{
    uint32_t r = (s & 15) + (d & 15) + R.x;
    if (r > 9) r += 6;
    r += (s & 0xF0) + (d & 0xF0);
    R.c = R.x = r > 0x99;
    if (R.c) r -= 0xA0;
    r &= 0xFF;
    R.n = (r & 0x80) != 0;
    if (r) R.z = 0;
    return r;
}
static inline uint32_t rc_sbcd(uint32_t s, uint32_t d)
{
    uint32_t r = (d & 15) - (s & 15) - R.x;
    if (r > 9) r -= 6;
    r += (d & 0xF0) - (s & 0xF0);
    R.c = R.x = r > 0x99;
    if (R.c) r += 0xA0;
    r &= 0xFF;
    R.n = (r & 0x80) != 0;
    if (r) R.z = 0;
    return r;
}

enum { RC_ASL, RC_ASR, RC_LSL, RC_LSR, RC_ROL, RC_ROR, RC_ROXL, RC_ROXR };
static inline uint32_t rc_shift(int kind, uint32_t v, uint32_t n, uint32_t m, uint32_t h)
{
    uint32_t c = 0, over = 0;
    for (uint32_t i = 0; i < n; i++) {
        switch (kind) {
        case RC_ASL: c = (v & h) != 0; v = (v << 1) & m; over |= c != ((v & h) != 0); R.x = (uint8_t)c; break;
        case RC_ASR: c = v & 1; v = (v >> 1) | (v & h); R.x = (uint8_t)c; break;
        case RC_LSL: c = (v & h) != 0; v = (v << 1) & m; R.x = (uint8_t)c; break;
        case RC_LSR: c = v & 1; v >>= 1; R.x = (uint8_t)c; break;
        case RC_ROL: c = (v & h) != 0; v = ((v << 1) | c) & m; break;
        case RC_ROR: c = v & 1; v = (v >> 1) | (c ? h : 0); break;
        case RC_ROXL: c = (v & h) != 0; v = ((v << 1) | R.x) & m; R.x = (uint8_t)c; break;
        default: c = v & 1; v = (v >> 1) | (R.x ? h : 0); R.x = (uint8_t)c; break;
        }
    }
    R.c = (uint8_t)(n ? c : (kind >= RC_ROXL ? R.x : 0));
    R.v = (uint8_t)over;
    R.n = (v & h) != 0;
    R.z = v == 0;
    return v;
}

/* mulu and muls, 38 and 2 a set bit of the source (muls, of its bit changes), BlastEm's
 * mulu_cycles and muls_cycles */
static inline uint32_t rc_mulu_cycles(uint32_t s)
{
    uint32_t c = 38;
    for (s &= 0xFFFF; s; s >>= 1) c += 2 * (s & 1);
    return c;
}
static inline uint32_t rc_muls_cycles(uint32_t s) { return rc_mulu_cycles((s << 1) ^ s); }
