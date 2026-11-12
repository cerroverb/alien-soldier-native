/* The Z80's sample player without its instructions (--slowdown off), the program of src/z80.c,
 * with its ring, its tables and its mailbox, run from one access the 68k or the YM2612 can see to
 * the next. Between two such accesses the instructions only take time, their Zilog cycles (src/z80.c's
 * T() counts, the instructions it lists between the two accesses) are summed, and a DJNZ wait is
 * 13 cycles a turn less 5 for the last, so a level's wait is a per-sample value (the request's
 * $1FE0, C'). The paths are the program's, which one a byte takes (the ring's fill, $1FFF) is
 * decided from the same data, so the time between levels is the program's.
 *
 * Kept from src/z80.c
 * - the 68k's requests, the header and bank at $1FE6-$1FE9, the wait at $1FFE (bit 7, two
 *   samples mixed, their headers at $1F80 and $1FA0, their flags at $1F86 / $1FA6 and $1F87 /
 *   $1FA7), the state at $1FFD and $1FFC, FM 6's pan at $1FF8 / $1FF9 / $1FFA, $1F2A while the
 *   player is between a YM2612 address and its data, $1FFF set during the VBlank's DMAs,
 * - every byte from the bank window into the ring ($0C00, $0D00 for the first of two slots),
 *   turned into two levels by the tables at $0B00 and $0A00 (two slots, their sums looked up at
 *   $0800), each written to the YM2612's register $2A through z80_player_ym,
 * - the times of those accesses, an access is made when its instruction starts before the
 *   client's time, at the instruction's end, one to the 68k's bus waits for a DMA from it and
 *   takes 3 cycles more, the YM2612's busy flag.
 * A bus hold stops src/z80.c's Z80 at the end of the instruction under way, here each gap keeps
 * its instructions' lengths (zp.n_len, a DJNZ wait one entry), read only to find where a hold
 * stops it. The trace callback (z80_player_trace) is not called.
 *
 * Checked, make z80test (the oracle's traces, every write at its time) and test/z80diff.c (both
 * players on generated activity, it also reaches the two paths marked below that no trace does).
 *
 * The player's place is a resume point (zp.n_at) and the gap to the next access's start, EV.
 * Its registers are zp's (B, C the count, D, E the ring's write position, H, L the source, A'
 * the level, C' the wait, IX and IY), so a state holds them as it holds src/z80.c's. */
#include <string.h>
#include "mem.h"
#include "z80.h"

#define CYCLE 15
#define BANK_WAIT (3 * CYCLE)
#define PROGRAM 0x083E70u
#define PROGRAM_SIZE 0xC00
#define GRID_ORIGIN 788                 /* (as src/z80.c's) */

int z80_player_native;

static uint8_t m(uint16_t a) { return z80_mem[a & 0x1FFF]; }
static void mw(uint16_t a, uint8_t v) { z80_mem[a & 0x1FFF] = v; }

/* an access to the 68k's bus (src/z80.c bus_access) */
static void bus_access(void)
{
    if (zp.zc < zp.dma_end) {
        zp.zc = zp.dma_end;
        if (zp.dma_more) zp.dma_wait = 1;
    }
    zp.zc += BANK_WAIT;
}

/* a read through HL or IY, the RAM, or the bank window (every bank the program sets is ROM) */
static uint8_t rd(uint16_t a)
{
    if (a < 0x4000) return z80_mem[a & 0x1FFF];
    if (a < 0x6000) return zp.zc < zp.ym_free ? 0x80 : 0;
    if (a < 0x8000) return 0xFF;
    bus_access();
    return rom8(zp.bank | (a & 0x7FFF));
}

static void ym(int port, uint8_t v)
{
    if (port & 1) z80_player_ym_busy(zp.zc);
    if (z80_player_ym) z80_player_ym(port, v);
}

static void bank_bit(uint8_t v) { zp.bank = ((zp.bank >> 1) | (uint32_t)(v & 1) << 23) & 0xFF8000; }

/* LDI, (DE) = (HL), both up, BC down */
static void ldi(uint16_t *hl, uint16_t *de, uint16_t *bc)
{
    mw(*de, rd(*hl));
    (*hl)++; (*de)++; (*bc)--;
}

#define BC ((uint16_t)(zp.b << 8 | zp.c))
#define HL ((uint16_t)(zp.h << 8 | zp.l))
#define DE ((uint16_t)(zp.d << 8 | zp.e))
static void set_bc(uint16_t v) { zp.b = (uint8_t)(v >> 8); zp.c = (uint8_t)v; }
static void set_hl(uint16_t v) { zp.h = (uint8_t)(v >> 8); zp.l = (uint8_t)v; }
static void set_de(uint16_t v) { zp.d = (uint8_t)(v >> 8); zp.e = (uint8_t)v; }

/* ---- the gaps, the instructions between two accesses ---- */

/* a DJNZ wait of n turns (0, 256), 13 cycles a turn, 8 the last */
static uint32_t djnz(uint8_t n) { return (n ? n : 256u) * 13 - 5; }

static void gap_add(const uint8_t *len, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        if (zp.n_nlen < sizeof zp.n_len) zp.n_len[zp.n_nlen++] = len[i];
        zp.n_gap += len[i];
    }
}
#define G(...) gap_add((const uint8_t[]){ __VA_ARGS__ }, sizeof((const uint8_t[]){ __VA_ARGS__ }))
static void gap_djnz(uint8_t n)                         /* (an entry 0, then the turns) */
{
    if (zp.n_nlen + 2u <= sizeof zp.n_len) { zp.n_len[zp.n_nlen++] = 0; zp.n_len[zp.n_nlen++] = n; }
    zp.n_gap += djnz(n);
}
static void gap_rep(uint8_t len, int n) { while (n--) gap_add(&len, 1); }
static void gap_clear(void) { zp.n_gap = 0; zp.n_nlen = 0; }

/* where src/z80.c's Z80 stops for a hold taken at t, the end of the instruction under way, the
 * first instruction's end at or after t (it runs every instruction that starts before t) */
static uint64_t gap_stop(uint64_t t)
{
    uint64_t b = zp.zc;
    for (unsigned i = 0; i < zp.n_nlen; i++) {
        if (zp.n_len[i]) {
            b += (uint64_t)zp.n_len[i] * CYCLE;
            if (b >= t) return b;
            continue;
        }
        unsigned n = zp.n_len[++i] ? zp.n_len[i] : 256u;
        uint64_t turn = 13 * CYCLE, last = b + (uint64_t)(13 * n - 5) * CYCLE;
        if (t <= last) {
            uint64_t k = (t - b + turn - 1) / turn;              /* the turns' ends, b + 13 k */
            return k < n ? b + k * turn : last;
        }
        b = last;
    }
    return b;
}

/* the next access, once the gap has passed, its instruction (`len` cycles) starts, if that is
 * before the client's time, the access falls at its end. Otherwise the player stops here (zp.n_at)
 * until it is. */
#define FALL __attribute__((fallthrough))
#define EV(L, len) \
    zp.n_at = (L); FALL; case (L): \
    if (zp.dma_wait || zp.zc + (uint64_t)zp.n_gap * CYCLE >= zp.now) return 0; \
    zp.zc += ((uint64_t)zp.n_gap + (len)) * CYCLE; gap_clear()

/* a poll that read no change, the program reads the same location every `period` cycles, and
 * nothing it reads changes until the 68k holds the bus (the run stops there), so the polls before
 * the client's time are passed over to the last one */
static void poll_skip(uint32_t period, uint32_t len)
{
    uint64_t p = (uint64_t)period * CYCLE, next = zp.zc - (uint64_t)len * CYCLE + p;
    if (next < zp.now) zp.zc += (zp.now - 1 - next) / p * p;
}

/* ---- two slots ---- */

/* the slots' records (src/z80.c at $01F0), slot 0 the first ($1F80, ring $0D00, record $1FC0,
 * source $1F90, flags $1F86 / $1F87), slot 1 the second ($1FA0, $0C00, $1FC4, $1FB0, $1FA6 /
 * $1FA7) */
static uint16_t rec(int s) { return (uint16_t)(0x1FC0 + 4 * s); }
static uint16_t src(int s) { return (uint16_t)(0x1F90 + 0x20 * s); }
static uint16_t flag6(int s) { return (uint16_t)(0x1F86 + 0x20 * s); }

/* a playing slot's byte in a half ($029E-$02B3, $02B7-$02C9 and their copies at $04D9, $04FE)
 * its two levels added to IX's and IY's sums. The tables' page is $0B for the first slot (ld
 * h,$0B), its ring's page less one for the second (dec h). `check`, its ring's emptiness after
 * the byte, the record's flag cleared (returns 1 then), `keep`, A' = its read position */
static int slot_byte(int s, int check, int keep)
{
    uint16_t r = rec(s);
    uint8_t pos = m((uint16_t)(r + 2)), page = m((uint16_t)(r + 3)), d = (uint8_t)(pos + 1);
    uint8_t byte = m((uint16_t)(page << 8 | pos));
    uint8_t h = s ? (uint8_t)(page - 1) : 0x0B;
    uint8_t a = (uint8_t)(m((uint16_t)(r + 1)) + m((uint16_t)(h << 8 | byte)));
    zp.ix = (uint16_t)(zp.ix + a);
    h--;
    a = (uint8_t)(a + m((uint16_t)(h << 8 | byte)));
    zp.iy = (uint16_t)(zp.iy + a);
    mw((uint16_t)(r + 1), a);
    mw((uint16_t)(r + 2), d);
    if (keep) zp.a2 = d;
    if (check && (uint8_t)(m((uint16_t)(src(s) + 2)) - d) == 0) { mw(r, 0); return 1; }
    return 0;
}

/* a slot not playing, $80 to each sum, `keep`, A' = its read position (pop hl, ld a,l, ex af) */
static void slot_idle(int s, int keep)
{
    zp.ix = (uint16_t)(zp.ix + 0x80);
    zp.iy = (uint16_t)(zp.iy + 0x80);
    if (keep) zp.a2 = m((uint16_t)(rec(s) + 2));
}

/* $042F-$044B / $066A-$0686, loads that only take time, to the second sum's output */
static void pad139(void) { G(4, 4, 4, 7, 10); gap_rep(20, 5); G(10); }

/* ---- the program ---- */

/* the player from its resume point to the client's time, 0 when it stops */
static int run(void)
{
    uint16_t hl, de, bc;
    int s = zp.n_half;                  /* (the slot whose source turn it is, the half's) */
    switch (zp.n_at) {
    case 0:
    /* power on ($0000-$005A), FM 6's pan 0, FM 6 keyed off, the DAC off, the mailbox cleared */
    G(4, 4, 4, 10, 7); EV(1, 13); mw(0x1F2A, 1);
    G(20, 20, 10); EV(2, 10); ym(2, 0xB6);
    G(6); EV(3, 10); ym(3, 0x00);
    G(20, 20, 10); EV(4, 10); ym(0, 0x28);
    G(6); EV(5, 10); ym(1, 0x06);
    G(20, 20, 6); EV(6, 10); ym(0, 0x2B);
    G(6, 4); EV(7, 7); ym(1, 0x00);
    zp.n_i = 0;
    FALL; case 8: {
        static const uint16_t clear[12] = { 0x1FFF, 0x1FFE, 0x1FFD, 0x1FFC, 0x1FFA, 0x1FF9, 0x1FF8,
                                            0x1F86, 0x1FA6, 0x1F87, 0x1FA7, 0x1F2A };
        zp.n_at = 8;
        while (zp.n_i < 12) {
            if (zp.dma_wait || zp.zc >= zp.now) return 0;
            zp.zc += 13 * CYCLE;
            mw(clear[zp.n_i++], 0);
        }
    }
    goto idle;

    /* idle ($005D), ld a,($1FFE), or a, jp z (27 cycles a pass) */
idle:
    EV(10, 13); zp.n_req = m(0x1FFE);
    if (!zp.n_req) { poll_skip(27, 13); G(4, 10); goto idle; }
    G(4, 10);
    goto request;

    /* a request ($0064), its value in n_req, $1F2A = it, bit 7 the mixer. One sample, its wait to
     * $1FE0, $1FFE cleared, IY = its header, $1FFC = $1FFB, FM 6's pan in A' ($1FFA when $1FFD
     * bit 7 is set, else $1FF9), the bank ($1FE9 bit 7, then $1FE8's eight bits) */
request:
    EV(11, 13); mw(0x1F2A, zp.n_req);
    G(4, 10);
    if (zp.n_req & 0x80) goto mixer;
    mw(0x1FE0, zp.n_req);
    G(13, 4); EV(12, 13); mw(0x1FFE, 0);
    EV(13, 20); zp.iy = (uint16_t)(m(0x1FE6) | m(0x1FE7) << 8);
    EV(14, 13); zp.n_v = m(0x1FFB);
    EV(15, 13); mw(0x1FFC, zp.n_v);
    EV(16, 13); zp.n_v = m(0x1FFD);
    G(4, 10);
    if (zp.n_v & 0x80) { EV(17, 13); zp.a2 = m(0x1FFA); G(4); }
    else { EV(18, 13); zp.a2 = m(0x1FF9); G(12, 4); }
    EV(19, 13); bank_bit((uint8_t)(m(0x1FE9) >> 7));            /* ld a,($1FE9), rlca, ld ($6000),a */
    G(4, 13, 7); EV(20, 13);                                     /* ld a,($1FE8), eight bits to the bank */
    for (int k = 0; k < 8; k++) { bank_bit((uint8_t)(m(0x1FE8) >> k)); G(13, 4, k < 7 ? 13 : 8); }
    G(4); EV(21, 13); mw(0x1F2A, 0);
    /* the header through IY, the data's address, then its first 128 bytes to the ring at $0C00,
     * four at a time once $1FFF is clear */
    EV(22, 19); zp.l = rd(zp.iy);
    EV(23, 19); zp.h = rd((uint16_t)(zp.iy + 1));
    set_de(0x0C00); set_bc(0x0080);
    G(10, 10);
copy:
    EV(24, 13);
    if (m(0x1FFF)) { poll_skip(27, 13); G(4, 10); goto copy; }
    G(4, 10);
    zp.n_i = 0;
    FALL; case 25:
    zp.n_at = 25;
    while (zp.n_i < 4) {
        if (zp.dma_wait || zp.zc + (uint64_t)zp.n_gap * CYCLE >= zp.now) return 0;
        zp.zc += ((uint64_t)zp.n_gap + 16) * CYCLE; gap_clear();
        hl = HL; de = DE; bc = BC;
        ldi(&hl, &de, &bc);
        set_hl(hl); set_de(de); set_bc(bc);
        zp.n_i++;
    }
    G(10);
    if (BC) goto copy;
    EV(26, 19); zp.n_v = rd((uint16_t)(zp.iy + 2));
    EV(27, 19); zp.b = rd((uint16_t)(zp.iy + 3));
    /* BC = the length less 128 (sub $80, jp nc, dec b, ld c,a), exx, ld a,$80 */
    G(7, 10);
    if (zp.n_v < 0x80) { zp.b--; G(4); }
    zp.c = (uint8_t)(zp.n_v - 0x80);
    G(4, 4, 7); EV(28, 13); mw(0x1F2A, 0x80);
    G(20, 20, 4, 10); EV(29, 10); ym(2, 0xB6);
    G(6); EV(30, 7); ym(3, zp.a2);
    G(20, 20, 10); EV(31, 10); ym(0, 0x28);
    G(6); EV(32, 10); ym(1, 0x06);
    G(20, 20, 6); EV(33, 10); ym(0, 0x2B);
    G(6); EV(34, 10); ym(1, 0x80);
    /* C' the wait, the source address at $1FE4 (push hl), the read position $1FE2 = $0C00, the
     * level $80 in A' */
    zp.c2 = m(0x1FE0);
    mw(0x1FE4, zp.l); mw(0x1FE5, zp.h);
    mw(0x1FE2, 0x00); mw(0x1FE3, 0x0C);
    zp.a2 = 0x80;
    G(10, 10, 13, 4, 4, 10, 11, 10, 16, 7, 4, 4); EV(35, 13); mw(0x1F2A, 0);
    G(10);

    /* a byte ($017C), the count spent, or a request, else its two levels */
byte:
    G(4, 4, 10);
    if (zp.b & 0x80) { G(4, 10); zp.iy++; goto last; }          /* (jp m, nop, inc iy) */
    G(4, 10);
    if (!BC) goto last;
    EV(40, 13); zp.n_req = m(0x1FFE);
    G(4, 10);
    if (zp.n_req) { G(10); goto request; }
    /* the byte at ($1FE2), the position on (its low byte), level + $0B00[byte] (the ring's page
     * less one) to the DAC */
    zp.n_pos = m(0x1FE2); zp.n_page = m(0x1FE3);
    mw(0x1FE2, (uint8_t)(zp.n_pos + 1));
    zp.n_byte = m((uint16_t)(zp.n_page << 8 | zp.n_pos));
    zp.d = zp.n_page;
    G(16, 4, 4, 4, 13, 4, 7, 4, 4); EV(41, 7); mw(0x1F2A, 0x40);
    zp.a2 = (uint8_t)(zp.a2 + m((uint16_t)((zp.n_page - 1) << 8 | zp.n_byte)));
    G(4, 7, 4, 4); EV(42, 7); ym(0, 0x2A);
    G(4); EV(43, 13); ym(1, zp.a2);
    EV(44, 7); mw(0x1F2A, 0);
    /* the wait, the second level (+ $0A00[byte]), between them two bytes to the ring when it is
     * empty (once $1FFF is clear), or when it holds 128 bytes or fewer and $1FFF is clear,
     * fuller, a read through IY that only takes time */
    zp.a2 = (uint8_t)(zp.a2 + m((uint16_t)((zp.n_page - 2) << 8 | zp.n_byte)));
    G(4, 4); gap_djnz(zp.c2); G(4, 4, 7, 4, 4);
    zp.n_v = (uint8_t)(zp.n_pos + 1 - zp.e);                    /* cp e */
    if (!zp.n_v) {                                              /* (no oracle trace reaches this, z80diff) */
        G(12);
        for (;;) {
            EV(45, 13);
            if (!m(0x1FFF)) break;
            poll_skip(34, 13); G(4, 7, 10);
        }
        G(4, 12);
        goto refill;
    }
    G(7, 10);
    if (zp.n_v & 0x80) {
        EV(46, 13);
        if (!m(0x1FFF)) { G(4, 7); goto refill; }
        zp.iy = (uint16_t)(zp.iy + 3);
        G(4, 12, 4, 4, 10, 10, 10, 10);
        goto second;
    }
    EV(47, 19); rd(zp.iy);
    zp.iy = (uint16_t)(zp.iy + 4);
    G(10, 4, 4, 10, 10, 10, 10);
    goto second;
refill:                                                         /* pop hl, ldi, ldi, push hl */
    G(10); EV(48, 16);
    hl = (uint16_t)(m(0x1FE4) | m(0x1FE5) << 8); de = DE; bc = BC;
    ldi(&hl, &de, &bc);
    set_hl(hl); set_de(de); set_bc(bc);
    EV(49, 16);
    hl = HL; de = DE; bc = BC;
    ldi(&hl, &de, &bc);
    set_hl(hl); set_de(de); set_bc(bc);
    mw(0x1FE4, zp.l); mw(0x1FE5, zp.h);
    G(11);
second:                                                         /* $016B, the second level */
    G(4); EV(50, 7); mw(0x1F2A, 0x40);
    G(4, 4, 4, 4); EV(51, 7); ym(0, 0x2A);
    G(4); EV(52, 13); ym(1, zp.a2);
    EV(53, 7); mw(0x1F2A, 0);
    G(4); gap_djnz(zp.c2); G(4, 4);
    goto byte;

    /* the source spent ($0192-$01ED), E less the byte copied past the end (E + C), the ring
     * played out to E, a request still taken after each byte */
last:
    zp.e = (uint8_t)(zp.e + zp.c);
    G(7, 4, 4, 4, 4, 4);
last_byte:
    zp.n_pos = m(0x1FE2); zp.n_page = m(0x1FE3);
    mw(0x1FE2, (uint8_t)(zp.n_pos + 1));
    zp.n_byte = m((uint16_t)(zp.n_page << 8 | zp.n_pos));
    zp.d = zp.n_page;
    G(16, 4, 4, 4, 13, 4, 7, 4, 4); EV(60, 7); mw(0x1F2A, 0x40);
    zp.a2 = (uint8_t)(zp.a2 + m((uint16_t)((zp.n_page - 1) << 8 | zp.n_byte)));
    G(4, 7, 4, 4); EV(61, 7); ym(0, 0x2A);
    G(4); EV(62, 13); ym(1, zp.a2);
    EV(63, 7); mw(0x1F2A, 0);
    zp.a2 = (uint8_t)(zp.a2 + m((uint16_t)((zp.n_page - 2) << 8 | zp.n_byte)));
    zp.iy = (uint16_t)(zp.iy + 9);
    G(4, 4); gap_djnz(zp.c2); G(4, 4, 7, 4, 4, 4); gap_rep(10, 9); G(4);
    EV(64, 7); mw(0x1F2A, 0x40);
    G(4, 4, 4, 4); EV(65, 7); ym(0, 0x2A);
    G(4); EV(66, 13); ym(1, zp.a2);
    EV(67, 7); mw(0x1F2A, 0);
    zp.iy++;
    G(4); gap_djnz(zp.c2); G(4, 4, 4, 4, 10, 4, 10);
    if ((uint8_t)(zp.n_pos + 1) == zp.e) goto end;
    EV(68, 13); zp.n_req = m(0x1FFE);
    G(4, 10);
    if (zp.n_req) { G(10); goto request; }
    goto last_byte;

    /* the end ($06CE), FM 6's pan from $1FF8, the DAC off, $1FFC and $1FFD cleared, idle */
end:
    G(7); EV(70, 13); mw(0x1F2A, 0x80);
    G(20, 20, 10); EV(71, 10); ym(2, 0xB6);
    G(6); EV(72, 13); zp.n_v = m(0x1FF8);
    EV(73, 7); ym(3, zp.n_v);
    G(20, 20, 10); EV(74, 10); ym(0, 0x2B);
    G(6, 4); EV(75, 7); ym(1, 0x00);
    EV(76, 13); mw(0x1FFC, 0);
    EV(77, 13); mw(0x1FFD, 0);
    EV(78, 13); mw(0x1F2A, 0);
    G(10);
    goto idle;

    /* two slots ($01F0), $1FFE cleared, $1FFC = $1FFB, FM 6 on both sides, the DAC on, the rings
     * and records set */
mixer:
    G(4); EV(80, 13); mw(0x1FFE, 0);
    EV(81, 13); zp.n_v = m(0x1FFB);
    EV(82, 13); mw(0x1FFC, zp.n_v);
    G(10); EV(83, 10); ym(2, 0xB6);
    G(4); EV(84, 10); ym(3, 0xC0);
    G(20, 20, 10); EV(85, 10); ym(0, 0x28);
    G(4); EV(86, 10); ym(1, 0x06);
    G(4, 20, 20); EV(87, 10); ym(0, 0x2B);
    G(4); EV(88, 10); ym(1, 0x80);
    mw(0x1FC2, 0x00); mw(0x1FC3, 0x0D); mw(0x1F92, 0x00); mw(0x1F93, 0x0D);
    mw(0x1FC6, 0x00); mw(0x1FC7, 0x0C); mw(0x1FB2, 0x00); mw(0x1FB3, 0x0C);
    mw(0x1FC1, 0x80); mw(0x1FC5, 0x80);
    mw(0x1FC0, 0); mw(0x1FC4, 0); mw(0x1F90, 0); mw(0x1FB0, 0);
    G(4, 10, 16, 16, 10, 16, 16, 7, 13, 13, 4, 13, 13, 13, 13); EV(89, 13); mw(0x1F2A, 0);
    G(10, 10, 10, 4, 10);
    zp.n_half = 0;

    /* a half ($028E, $04C9), a byte of each playing slot, the first levels' sum to the DAC, a
     * slot's source turn (the first slot's in the first half, the second's in the other), the
     * second levels' sum to the DAC, a request ends the mixing. In the first half the first slot
     * keeps A' and the second's ring is checked, in the other the reverse */
half:
    s = zp.n_half;
    zp.ix = zp.iy = 0x0800;
    if (!s) {
        if (m(rec(0)) & 1) { slot_byte(0, 0, 1); G(7, 14, 14, 10, 10, 7, 10, 4, 4, 7, 7, 7, 4, 15, 4, 7, 4, 15, 4, 20, 4, 4); }
        else { slot_idle(0, 1); G(7, 14, 14, 10, 10, 12, 10, 4, 4, 7, 15, 15, 4, 4, 7, 20, 20, 10); }
        if (m(rec(1)) & 1) {
            G(10, 7, 10, 4, 4, 7, 4, 7, 4, 15, 4, 7, 4, 15, 4, 20, 13, 4);
            if (slot_byte(1, 1, 0)) G(12, 13); else G(7, 4, 4, 10);
        } else { slot_idle(1, 0); G(10, 12, 10, 7, 15, 15, 4, 10, 20, 20, 20, 20, 10); }
    } else {
        if (m(rec(0)) & 1) {
            G(7, 14, 14, 10, 10, 7, 10, 4, 4, 7, 7, 7, 4, 15, 4, 7, 4, 15, 4, 20, 13, 4);
            if (slot_byte(0, 1, 0)) G(12, 13); else G(7, 4, 4, 10);
        } else { slot_idle(0, 0); G(7, 14, 14, 10, 10, 12, 10, 7, 15, 15, 7, 10, 20, 20, 20, 20, 10); }
        if (m(rec(1)) & 1) { slot_byte(1, 0, 1); G(10, 7, 10, 4, 4, 7, 4, 7, 4, 15, 4, 7, 4, 15, 4, 20, 4, 4); }
        else { slot_idle(1, 1); G(10, 12, 10, 4, 4, 7, 15, 15, 4, 4, 4, 20, 20, 10); }
    }
    G(4); EV(90, 7); mw(0x1F2A, 0x40);
    G(19, 4); EV(91, 7); ym(0, 0x2A);
    G(4); EV(92, 7); ym(1, m(zp.ix));
    EV(93, 7); mw(0x1F2A, 0);
    G(4);

    /* the slot's source turn ($02E3 / $051E), streaming, four bytes to its ring when it holds 64
     * or fewer (once $1FFF is clear), and the slot played once it holds more, a new header asked
     * for ($1F86 bit 7) taken ($40) and started at the next turn, the source done, the slot
     * stopped when its ring is empty, and the mixing ended when neither slot has a flag */
    zp.n_v = m(src(s));                                         /* pop af, F */
    if (zp.n_v & 1) {
        zp.n_pos = (uint8_t)(zp.a2 - m((uint16_t)(src(s) + 2)));  /* the read position less the write */
        G(10, 10, 10, 10, 4, 4, 10);
        if (!zp.n_pos) {
            for (;;) {
                EV(94, 13);
                if (!m(0x1FFF)) break;
                poll_skip(27, 13); G(4, 10);
            }
            G(4, 10, 7, 10);
            goto mix_refill;
        }
        if (zp.n_pos < 0xC0) { mw(rec(s), 1); G(7, 10, 7, 13, 7); goto mix_flag; }
        G(7, 10); EV(95, 13);
        G(4, 10);
        if (m(0x1FFF)) goto mix_flag;
        goto mix_refill;
    }
    G(10, 10, 10, 10);
    if (zp.n_v & 0x40) goto mix_start;
    G(4, 4, 4, 10, 20, 20); EV(96, 13); zp.n_v = m(flag6(s));
    if (zp.n_v & 0x80) { G(4, 10, 7); goto mix_take; }
    if (zp.n_v) {
        G(4, 10, 10, 10, 4, 4, 10);
        if (zp.a2 == m((uint16_t)(src(s) + 2))) {
            mw(rec(s), 0);
            G(4, 13); EV(97, 13); mw(flag6(s), 0);
            EV(98, 13); mw((uint16_t)(flag6(s) + 1), 0);
            goto mix_other;
        }
        G(7, 20, 20, 10); pad139();
        goto out2;
    }
    G(4, 10, 10, 4, 7, 10, 20, 20, 10);
mix_other:                                                      /* $0428 / $0663, the other slot's flag, neither, the end */
    EV(99, 13); zp.n_v = m(flag6(!s));
    G(4, 10);
    if (!zp.n_v) goto end;
    pad139();
    goto out2;
mix_flag:                                                       /* $039C / $05D7 */
    EV(100, 13); zp.n_v = m(flag6(s));
    if (zp.n_v & 0x80) { G(4, 10, 7); goto mix_take; }
    G(4, 10, 4, 7, 10, 12, 4); gap_rep(20, 10); G(10);
    goto out2;
mix_take:                                                       /* $03AB / $05E6 */
    EV(101, 13); mw(flag6(s), 0x40);
    mw(src(s), 0x40);
    G(13, 4); gap_rep(20, 10); G(10);
    goto out2;
mix_refill:                                                     /* $0308 / $0543, the bank, then four bytes */
    {
        uint8_t c = m((uint16_t)(src(s) + 4)), b = m((uint16_t)(src(s) + 5));
        bank_bit((uint8_t)(b >> 7));                            /* rlc b, ld (hl),b */
        for (int k = 0; k < 8; k++) bank_bit((uint8_t)(c >> k));
    }
    G(10, 10, 8, 7, 4);
    for (int k = 0; k < 7; k++) G(7, 4);
    G(7, 10, 10);
    zp.n_i = 0;
    FALL; case 102:
    zp.n_at = 102;
    while (zp.n_i < 4) {
        if (zp.dma_wait || zp.zc + (uint64_t)zp.n_gap * CYCLE >= zp.now) return 0;
        zp.zc += ((uint64_t)zp.n_gap + 16) * CYCLE; gap_clear();
        uint16_t a = src(s);
        hl = (uint16_t)(m((uint16_t)(a + 6)) | m((uint16_t)(a + 7)) << 8);
        bc = (uint16_t)(m((uint16_t)(a + 8)) | m((uint16_t)(a + 9)) << 8);
        de = (uint16_t)((m((uint16_t)(a + 3)) << 8 | m((uint16_t)(a + 2))) + zp.n_i);
        ldi(&hl, &de, &bc);
        mw((uint16_t)(a + 6), (uint8_t)hl); mw((uint16_t)(a + 7), (uint8_t)(hl >> 8));
        mw((uint16_t)(a + 8), (uint8_t)bc); mw((uint16_t)(a + 9), (uint8_t)(bc >> 8));
        zp.n_i++;
    }
    {
        /* E four on (its low byte kept), the count 0 or past it ends the source (E less the bytes
         * copied past the end), else the source kept (push bc, push hl) */
        uint16_t a = src(s);
        uint8_t e = (uint8_t)(m((uint16_t)(a + 2)) + 4);
        bc = (uint16_t)(m((uint16_t)(a + 8)) | m((uint16_t)(a + 9)) << 8);
        if (!bc) { mw((uint16_t)(a + 2), e); mw(a, 0); G(10, 4, 13, 4, 13, 7, 4, 12); }
        else if (bc & 0x8000) { mw((uint16_t)(a + 2), (uint8_t)(e + (uint8_t)bc)); mw(a, 0); G(10, 4, 4, 10, 4, 4, 13, 4, 13); }
        else { mw((uint16_t)(a + 2), e); G(10, 4, 4, 10, 11, 11, 4, 13); }
    }
    goto out2;
mix_start:                                                      /* $044E / $0689, the slot starts, its header copied */
    mw(rec(s), 0); mw((uint16_t)(rec(s) + 2), 0); mw((uint16_t)(src(s) + 2), 0);
    mw((uint16_t)(rec(s) + 1), 0x80); mw(src(s), 1);
    G(4, 13, 13, 13, 7, 13, 7, 13); EV(103, 13); mw(0x1F2A, 1);
    EV(104, 13); zp.n_v = m(0x1FFB);
    EV(105, 13); mw(0x1FFC, zp.n_v);
    G(10); EV(106, 10);
    mw((uint16_t)(src(s) + 4), m((uint16_t)(0x1F80 + 0x20 * s))); mw((uint16_t)(src(s) + 5), m((uint16_t)(0x1F81 + 0x20 * s)));
    EV(107, 10);
    mw((uint16_t)(src(s) + 6), m((uint16_t)(0x1F82 + 0x20 * s))); mw((uint16_t)(src(s) + 7), m((uint16_t)(0x1F83 + 0x20 * s)));
    EV(108, 10);
    mw((uint16_t)(src(s) + 8), m((uint16_t)(0x1F84 + 0x20 * s))); mw((uint16_t)(src(s) + 9), m((uint16_t)(0x1F85 + 0x20 * s)));
    G(10, 11, 11, 11, 4); EV(109, 13); mw(0x1F2A, 0);
    G(4); gap_rep(20, 5); G(10);
    goto out2;

out2:                                                           /* $0344 / $057F, the second levels' sum */
    G(4); EV(110, 7); mw(0x1F2A, 0x40);
    G(19, 4); EV(111, 7); ym(0, 0x2A);
    G(4); EV(112, 7); ym(1, m(zp.iy));
    EV(113, 7); mw(0x1F2A, 0);
    G(4); EV(114, 13); zp.n_req = m(0x1FFE);
    G(4, 10);
    if (!zp.n_req) { zp.n_half ^= 1; goto half; }
    G(4, 4); EV(115, 13); mw(0x1F86, 0);                        /* (no oracle trace reaches a request here, z80diff) */
    EV(116, 13); mw(0x1FA6, 0);
    EV(117, 13); mw(0x1F87, 0);
    EV(118, 13); mw(0x1FA7, 0);
    G(4, 10);
    goto request;
    }
    return 0;
}

static int program_loaded(void)
{
    for (uint32_t i = 0; i < PROGRAM_SIZE; i++)
        if (z80_mem[i] != rom8(PROGRAM + i)) return 0;
    return 1;
}

void z80_native_run(uint32_t mclk)
{
    zp.now += mclk;
    if (zp.running == 1) zp.running = program_loaded() ? 2 : 3;
    if (zp.running != 2 || zp.bus_taken) return;
    run();
}

/* the Z80 starts again on the oracle's grid (src/z80.c restart) */
static uint64_t grid(void)
{
    uint64_t at = zp.now - zp.frame + GRID_ORIGIN;
    return zp.frame + (at + CYCLE - 1) / CYCLE * CYCLE - GRID_ORIGIN;
}

void z80_native_reset(uint16_t v)
{
    if (v & 0x100) {
        if (zp.running) return;
        zp.running = 1;
        zp.n_at = 0;
        gap_clear();
        zp.ym_free = 0;
        if (!zp.bus_taken) zp.zc = grid();
        return;
    }
    zp.running = 0;
}

/* a hold, src/z80.c's Z80 has run to the end of the instruction under way (n_hold, where it
 * stopped, the last access's end when that came at or after the hold), the release starts it
 * there again, on the grid. Out of the program it starts afresh (n_hold 0). */
void z80_native_busreq(uint16_t v)
{
    if (v & 0x100) {
        if (!zp.bus_taken) zp.n_hold = zp.running != 2 ? 0 : zp.zc >= zp.now ? zp.zc : gap_stop(zp.now);
        zp.bus_taken = 1;
        return;
    }
    if (zp.bus_taken && zp.running) {
        uint64_t g = grid();
        if (!zp.n_hold) zp.zc = g;
        else zp.zc = zp.zc + g - zp.n_hold;                     /* (n_hold - zc, the gap's part run) */
    }
    zp.bus_taken = 0;
}

void z80_native_dma(uint64_t end, int more)
{
    zp.dma_end = end;
    zp.dma_more = (uint8_t)(more != 0);
    if (zp.dma_wait && end) zp.zc = end;
    if (!more) zp.dma_wait = 0;
}
