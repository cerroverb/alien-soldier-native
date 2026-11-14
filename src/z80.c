/* The Z80's program ($083E70, $C00 bytes loaded at Z80 $0000 by SoundInit), a sample player,
 * ported to C an instruction at a time, after the design of gunstars' src/z80.c. The 68k asks
 * for a sample by writing its header's address and bank to $1FE6-$1FE9 and its wait to $1FFE
 * (bit 7 set, two samples mixed, their headers at $1F80 and $1FA0). The player streams the
 * sample from the bank window into a ring buffer in its RAM, a few bytes at a time between its
 * levels, and turns each byte into two levels for the YM2612's DAC (register $2A), the byte
 * indexes two tables of deltas ($0B00 for the first level, $0A00 for the second), each added to
 * the level. The waits between levels are DJNZ loops, the stack pointer is a data pointer (POP
 * AF / HL / DE / BC read the mailbox's records). The tables ($0800-$0BFF) came with the program.
 *
 * $1F2A is $40 (or $80 / 1 while the YM2612 is set up) while the Z80 is between a YM2612
 * address and its data, the 68k waits for it to clear before writing the chip itself. $1FFF is
 * set while the 68k's vertical blank runs its DMAs, the player copies from the bank window only
 * while it is clear (its reads through IY that only take time do not look).
 *
 * Time, as Genesis Plus GX (the oracle) runs a Z80, master clocks, 15 a Z80 cycle, an
 * instruction's cycles (the Zilog manual's) counted at its start, so its memory accesses fall at
 * its end, an access to the 68k's bus (the bank window, $8000-$FFFF) first waits for the end of
 * a VDP DMA from that bus, if one runs (z80_player_dma), then takes 3 cycles more, the YM2612
 * busy for 32 of its cycles (42 clocks each, on a grid from the frame's start) after a data
 * write (this program never reads it). The Z80 runs whole instructions while it is behind the
 * client's time, and not while the 68k holds its bus or its reset. The program never enables
 * interrupts. With --slowdown off src/z80_native.c runs the same program from access to access
 * (z80_player_native, set by the HAL, each entry point below hands over to it). */
#include <string.h>
#include "mem.h"
#include "z80.h"

uint8_t z80_mem[0x2000];
struct Z80Player zp;
void (*z80_player_ym)(int port, uint8_t value);

#define CYCLE 15
#define BANK_WAIT (3 * CYCLE)
#define YM_GRID 42
#define YM_BUSY 32
#define PROGRAM 0x083E70u                  /* in ROM */
#define PROGRAM_SIZE 0xC00

/* the flags this program tests (bits 3 and 5 are not kept, F never reaches memory) */
enum { FC = 0x01, FN = 0x02, FPV = 0x04, FH = 0x10, FZ = 0x40, FS = 0x80 };

/* ---- memory ---- */

/* the YM2612's status, bit 7 busy */
static uint8_t ym_status(void)
{
    return zp.zc < zp.ym_free ? 0x80 : 0;
}

/* the grid from the oracle's frame start, its core's clock begins the frame 788 master clocks
 * before the vertical interrupt (the native frame's start, 770 in H32, where the 18 do not
 * matter to this game) */
#define GRID_ORIGIN 788

void z80_player_ym_busy(uint64_t t)
{
    uint64_t at = t - zp.frame + GRID_ORIGIN;
    zp.ym_free = zp.frame + ((at + YM_GRID - 1) / YM_GRID + YM_BUSY) * YM_GRID - GRID_ORIGIN;
}

/* the Z80 starts again on the next master clock that is a Z80 cycle's, on the oracle's grid
 * (genesis.c gen_zbusreq_w and gen_zreset_w, Z80.cycles = ((cycles + 14) / 15) * 15, its
 * frame's clock, the native's grid is 788 later, 8 off a cycle) */
static void restart(void)
{
    uint64_t at = zp.now - zp.frame + GRID_ORIGIN;
    zp.zc = zp.frame + (at + CYCLE - 1) / CYCLE * CYCLE - GRID_ORIGIN;
}

/* an access to the 68k's bus, after the VDP's DMA from it, if one runs, then 3 cycles */
/* the Z80's accesses to the 68k's bus since the HAL last took the count, BlastEm holds the 68k
 * 8 of its cycles for each (genesis.c z80_read_bank, z80_write_bank, the bus's arbitration) */
uint32_t z80_player_bank_accesses;

static void bus_access(void)
{
    z80_player_bank_accesses++;
    if (zp.zc < zp.dma_end) {
        zp.zc = zp.dma_end;
        if (zp.dma_more) zp.dma_wait = 1;
    }
    zp.zc += BANK_WAIT;
}

void z80_player_dma(uint64_t end, int more)
{
    if (z80_player_native) { z80_native_dma(end, more); return; }
    zp.dma_end = end;
    zp.dma_more = (uint8_t)(more != 0);
    if (zp.dma_wait && end) zp.zc = end;           /* it waits on to this part's end */
    if (!more) zp.dma_wait = 0;
}

static uint8_t rd(uint16_t a)
{
    if (a < 0x4000) return z80_mem[a & 0x1FFF];         /* the RAM, twice */
    if (a < 0x6000) return ym_status();
    if (a < 0x8000) return 0xFF;                        /* (this program reads nothing there) */
    bus_access();
    return rom8(zp.bank | (a & 0x7FFF));                /* (every bank this program sets is ROM) */
}

static void wr(uint16_t a, uint8_t v)
{
    if (a < 0x4000) {
        z80_mem[a & 0x1FFF] = v;
    } else if (a < 0x6000) {
        if (a & 1) z80_player_ym_busy(zp.zc);
        if (z80_player_ym) z80_player_ym(a & 3, v);
    } else if (a < 0x6100) {                            /* the bank register, a bit a write */
        zp.bank = ((zp.bank >> 1) | (uint32_t)(v & 1) << 23) & 0xFF8000;
    } else if (a >= 0x8000) {
        bus_access();                                   /* (this program writes nothing there) */
    }
}

static uint16_t word(uint16_t a) { return (uint16_t)(rd(a) | rd((uint16_t)(a + 1)) << 8); }
static void wr_word(uint16_t a, uint16_t v) { wr(a, (uint8_t)v); wr((uint16_t)(a + 1), (uint8_t)(v >> 8)); }

/* ---- registers ---- */

#define BC ((uint16_t)(zp.b << 8 | zp.c))
#define DE ((uint16_t)(zp.d << 8 | zp.e))
#define HL ((uint16_t)(zp.h << 8 | zp.l))
static void set_bc(uint16_t v) { zp.b = (uint8_t)(v >> 8); zp.c = (uint8_t)v; }
static void set_de(uint16_t v) { zp.d = (uint8_t)(v >> 8); zp.e = (uint8_t)v; }
static void set_hl(uint16_t v) { zp.h = (uint8_t)(v >> 8); zp.l = (uint8_t)v; }
static void set_af(uint16_t v) { zp.a = (uint8_t)(v >> 8); zp.f = (uint8_t)v; }
#define FLAG(m) (zp.f & (m))

static void swap(uint8_t *x, uint8_t *y) { uint8_t t = *x; *x = *y; *y = t; }

static void exx(void)
{
    swap(&zp.b, &zp.b2); swap(&zp.c, &zp.c2);
    swap(&zp.d, &zp.d2); swap(&zp.e, &zp.e2);
    swap(&zp.h, &zp.h2); swap(&zp.l, &zp.l2);
}

static void ex_af(void) { swap(&zp.a, &zp.a2); swap(&zp.f, &zp.f2); }
static void ex_de_hl(void) { swap(&zp.d, &zp.h); swap(&zp.e, &zp.l); }

static int parity(uint8_t v) { v ^= v >> 4; v ^= v >> 2; v ^= v >> 1; return !(v & 1); }
static uint8_t sz(uint8_t v) { return (uint8_t)((v & FS) | (v ? 0 : FZ)); }

/* OR, XOR into A */
static void or8(uint8_t v)  { zp.a |= v; zp.f = (uint8_t)(sz(zp.a) | (parity(zp.a) ? FPV : 0)); }
static void xor8(uint8_t v) { zp.a ^= v; zp.f = (uint8_t)(sz(zp.a) | (parity(zp.a) ? FPV : 0)); }

static uint8_t add8(uint8_t n)
{
    unsigned s = (unsigned)zp.a + n;
    uint8_t r = (uint8_t)s;
    zp.f = (uint8_t)(sz(r) | (s > 0xFF ? FC : 0) | ((zp.a ^ n ^ r) & FH) | ((~(zp.a ^ n) & (zp.a ^ r) & 0x80) ? FPV : 0));
    return r;
}

/* SUB and CP, A less n */
static uint8_t sub8(uint8_t n)
{
    uint8_t r = (uint8_t)(zp.a - n);
    zp.f = (uint8_t)(sz(r) | FN | (zp.a < n ? FC : 0) | ((zp.a ^ n ^ r) & FH) | (((zp.a ^ n) & (zp.a ^ r) & 0x80) ? FPV : 0));
    return r;
}

static uint8_t inc8(uint8_t v)
{
    uint8_t r = (uint8_t)(v + 1);
    zp.f = (uint8_t)((zp.f & FC) | sz(r) | ((r & 0x0F) == 0 ? FH : 0) | (r == 0x80 ? FPV : 0));
    return r;
}

static uint8_t dec8(uint8_t v)
{
    uint8_t r = (uint8_t)(v - 1);
    zp.f = (uint8_t)((zp.f & FC) | sz(r) | FN | ((r & 0x0F) == 0x0F ? FH : 0) | (r == 0x7F ? FPV : 0));
    return r;
}

static void rlca(void)
{
    zp.a = (uint8_t)(zp.a << 1 | zp.a >> 7);
    zp.f = (uint8_t)((zp.f & (FS | FZ | FPV)) | (zp.a & 1));
}

static void rrca(void)
{
    zp.f = (uint8_t)((zp.f & (FS | FZ | FPV)) | (zp.a & 1));
    zp.a = (uint8_t)(zp.a >> 1 | zp.a << 7);
}

static uint8_t rlc(uint8_t v)
{
    uint8_t r = (uint8_t)(v << 1 | v >> 7);
    zp.f = (uint8_t)(sz(r) | (parity(r) ? FPV : 0) | (v >> 7));
    return r;
}

static uint16_t add16(uint16_t a, uint16_t b)
{
    unsigned s = (unsigned)a + b;
    zp.f = (uint8_t)((zp.f & (FS | FZ | FPV)) | ((a ^ b ^ s) >> 8 & FH) | (s > 0xFFFF ? FC : 0));
    return (uint16_t)s;
}

/* LDI, (DE) = (HL), both up, BC down, P/V set while BC is not 0 */
static void ldi(void)
{
    wr(DE, rd(HL));
    set_hl((uint16_t)(HL + 1));
    set_de((uint16_t)(DE + 1));
    set_bc((uint16_t)(BC - 1));
    zp.f = (uint8_t)((zp.f & (FS | FZ | FC)) | (BC ? FPV : 0));
}

static void push(uint16_t v)
{
    zp.sp = (uint16_t)(zp.sp - 1); wr(zp.sp, (uint8_t)(v >> 8));
    zp.sp = (uint16_t)(zp.sp - 1); wr(zp.sp, (uint8_t)v);
}

static uint16_t pop(void)
{
    uint16_t v = word(zp.sp);
    zp.sp = (uint16_t)(zp.sp + 2);
    return v;
}

/* ---- the program ---- */

#define T(n) (zp.zc += (n) * CYCLE)                 /* the instruction's cycles, at its start */
#define GO(n) do { zp.pc = (uint16_t)(n); return; } while (0)

/* the instruction at pc */
Z80TraceFn z80_player_trace;          /* (a native tool's, each instruction's time and pc) */

static void instruction(void)
{
    if (z80_player_trace) z80_player_trace(zp.zc, zp.pc);
    switch (zp.pc) {
    /* power on, FM 6 and the DAC silenced (part II's register $B6, FM 6's pan, = 0, FM 6
     * keyed off, the DAC off), the mailbox cleared */
    case 0x0000: T(4); GO(0x0001);   /* di */
    case 0x0001: T(4); GO(0x0002);   /* di */
    case 0x0002: T(4); GO(0x0003);   /* di */
    case 0x0003: T(10); zp.sp = 0x1F00; GO(0x0006);   /* ld sp,$1F00 */
    case 0x0006: T(7); zp.a = 0x01; GO(0x0008);   /* ld a,$01 */
    case 0x0008: T(13); wr(0x1F2A, zp.a); GO(0x000B);   /* ld ($1F2A),a */
    case 0x000B: T(20); zp.ix = word(0x0000); GO(0x000F);   /* ld ix,($0000) */
    case 0x000F: T(20); zp.ix = word(0x0000); GO(0x0013);   /* ld ix,($0000) */
    case 0x0013: T(10); set_hl(0x4002); GO(0x0016);   /* ld hl,$4002 */
    case 0x0016: T(10); wr(HL, 0xB6); GO(0x0018);   /* ld (hl),$B6 */
    case 0x0018: T(6); set_hl((uint16_t)(HL + 1)); GO(0x0019);   /* inc hl */
    case 0x0019: T(10); wr(HL, 0x00); GO(0x001B);   /* ld (hl),$00 */
    case 0x001B: T(20); zp.ix = word(0x0000); GO(0x001F);   /* ld ix,($0000) */
    case 0x001F: T(20); zp.ix = word(0x0000); GO(0x0023);   /* ld ix,($0000) */
    case 0x0023: T(10); set_hl(0x4000); GO(0x0026);   /* ld hl,$4000 */
    case 0x0026: T(10); wr(HL, 0x28); GO(0x0028);   /* ld (hl),$28 */
    case 0x0028: T(6); set_hl((uint16_t)(HL + 1)); GO(0x0029);   /* inc hl */
    case 0x0029: T(10); wr(HL, 0x06); GO(0x002B);   /* ld (hl),$06 */
    case 0x002B: T(20); zp.ix = word(0x0000); GO(0x002F);   /* ld ix,($0000) */
    case 0x002F: T(20); zp.ix = word(0x0000); GO(0x0033);   /* ld ix,($0000) */
    case 0x0033: T(6); set_hl((uint16_t)(HL - 1)); GO(0x0034);   /* dec hl */
    case 0x0034: T(10); wr(HL, 0x2B); GO(0x0036);   /* ld (hl),$2B */
    case 0x0036: T(6); set_hl((uint16_t)(HL + 1)); GO(0x0037);   /* inc hl */
    case 0x0037: T(4); xor8(zp.a); GO(0x0038);   /* xor a */
    case 0x0038: T(7); wr(HL, zp.a); GO(0x0039);   /* ld (hl),a */
    case 0x0039: T(13); wr(0x1FFF, zp.a); GO(0x003C);   /* ld ($1FFF),a */
    case 0x003C: T(13); wr(0x1FFE, zp.a); GO(0x003F);   /* ld ($1FFE),a */
    case 0x003F: T(13); wr(0x1FFD, zp.a); GO(0x0042);   /* ld ($1FFD),a */
    case 0x0042: T(13); wr(0x1FFC, zp.a); GO(0x0045);   /* ld ($1FFC),a */
    case 0x0045: T(13); wr(0x1FFA, zp.a); GO(0x0048);   /* ld ($1FFA),a */
    case 0x0048: T(13); wr(0x1FF9, zp.a); GO(0x004B);   /* ld ($1FF9),a */
    case 0x004B: T(13); wr(0x1FF8, zp.a); GO(0x004E);   /* ld ($1FF8),a */
    case 0x004E: T(13); wr(0x1F86, zp.a); GO(0x0051);   /* ld ($1F86),a */
    case 0x0051: T(13); wr(0x1FA6, zp.a); GO(0x0054);   /* ld ($1FA6),a */
    case 0x0054: T(13); wr(0x1F87, zp.a); GO(0x0057);   /* ld ($1F87),a */
    case 0x0057: T(13); wr(0x1FA7, zp.a); GO(0x005A);   /* ld ($1FA7),a */
    case 0x005A: T(13); wr(0x1F2A, zp.a); GO(0x005D);   /* ld ($1F2A),a */

    /* idle, wait for a request in $1FFE */
    case 0x005D: T(13); zp.a = rd(0x1FFE); GO(0x0060);   /* ld a,($1FFE) */
    case 0x0060: T(4); or8(zp.a); GO(0x0061);   /* or a */
    case 0x0061: T(10); GO(FLAG(FZ) ? 0x005D : 0x0064);   /* jp z,$005D */

    /* a request, bit 7 set runs the two slots' mixer ($01F0), otherwise one sample, its
     * wait (DJNZ turns a level) to $1FE0, its header at ($1FE6), FM 6's pan in A' (a
     * voice's, $1FFA, when $1FFD bit 7 is set, else a drum's, $1FF9), the bank ($1FE9 bit
     * 7, then $1FE8's eight bits) */
    case 0x0064: T(13); wr(0x1F2A, zp.a); GO(0x0067);   /* ld ($1F2A),a */
    case 0x0067: T(4); or8(zp.a); GO(0x0068);   /* or a */
    case 0x0068: T(10); GO(FLAG(FS) ? 0x01F0 : 0x006B);   /* jp m,$01F0 */
    case 0x006B: T(13); wr(0x1FE0, zp.a); GO(0x006E);   /* ld ($1FE0),a */
    case 0x006E: T(4); xor8(zp.a); GO(0x006F);   /* xor a */
    case 0x006F: T(13); wr(0x1FFE, zp.a); GO(0x0072);   /* ld ($1FFE),a */
    case 0x0072: T(20); zp.iy = word(0x1FE6); GO(0x0076);   /* ld iy,($1FE6) */
    case 0x0076: T(13); zp.a = rd(0x1FFB); GO(0x0079);   /* ld a,($1FFB) */
    case 0x0079: T(13); wr(0x1FFC, zp.a); GO(0x007C);   /* ld ($1FFC),a */
    case 0x007C: T(13); zp.a = rd(0x1FFD); GO(0x007F);   /* ld a,($1FFD) */
    case 0x007F: T(4); or8(zp.a); GO(0x0080);   /* or a */
    case 0x0080: T(10); GO(FLAG(FS) ? 0x0088 : 0x0083);   /* jp m,$0088 */
    case 0x0083: T(13); zp.a = rd(0x1FF9); GO(0x0086);   /* ld a,($1FF9) */
    case 0x0086: T(12); GO(0x008B);   /* jr $008B */
    case 0x0088: T(13); zp.a = rd(0x1FFA); GO(0x008B);   /* ld a,($1FFA) */
    case 0x008B: T(4); ex_af(); GO(0x008C);   /* ex af,af' */
    case 0x008C: T(13); zp.a = rd(0x1FE9); GO(0x008F);   /* ld a,($1FE9) */
    case 0x008F: T(4); rlca(); GO(0x0090);   /* rlca */
    case 0x0090: T(13); wr(0x6000, zp.a); GO(0x0093);   /* ld ($6000),a */
    case 0x0093: T(7); zp.b = 0x08; GO(0x0095);   /* ld b,$08 */
    case 0x0095: T(13); zp.a = rd(0x1FE8); GO(0x0098);   /* ld a,($1FE8) */
    case 0x0098: T(13); wr(0x6000, zp.a); GO(0x009B);   /* ld ($6000),a */
    case 0x009B: T(4); rrca(); GO(0x009C);   /* rrca */
    case 0x009C: if (--zp.b) { T(13); GO(0x0098); } T(8); GO(0x009E);   /* djnz $0098 */
    case 0x009E: T(4); xor8(zp.a); GO(0x009F);   /* xor a */
    case 0x009F: T(13); wr(0x1F2A, zp.a); GO(0x00A2);   /* ld ($1F2A),a */

    /* the header, the data's address (+0) and length (+2), its first 128 bytes to the ring
     * at $0C00, four at a time, each four once $1FFF (set while the 68k runs its DMAs) is
     * clear */
    case 0x00A2: T(19); zp.l = rd(zp.iy); GO(0x00A5);   /* ld l,(iy+0) */
    case 0x00A5: T(19); zp.h = rd(zp.iy + 1); GO(0x00A8);   /* ld h,(iy+1) */
    case 0x00A8: T(10); set_de(0x0C00); GO(0x00AB);   /* ld de,$0C00 */
    case 0x00AB: T(10); set_bc(0x0080); GO(0x00AE);   /* ld bc,$0080 */
    case 0x00AE: T(13); zp.a = rd(0x1FFF); GO(0x00B1);   /* ld a,($1FFF) */
    case 0x00B1: T(4); or8(zp.a); GO(0x00B2);   /* or a */
    case 0x00B2: T(10); GO(!FLAG(FZ) ? 0x00AE : 0x00B5);   /* jp nz,$00AE */
    case 0x00B5: T(16); ldi(); GO(0x00B7);   /* ldi */
    case 0x00B7: T(16); ldi(); GO(0x00B9);   /* ldi */
    case 0x00B9: T(16); ldi(); GO(0x00BB);   /* ldi */
    case 0x00BB: T(16); ldi(); GO(0x00BD);   /* ldi */
    case 0x00BD: T(10); GO(FLAG(FPV) ? 0x00AE : 0x00C0);   /* jp pe,$00AE */

    /* BC = the length less 128, the YM2612, FM 6's pan, FM 6 keyed off, the DAC on. The
     * other register set, HL' = $1F2A ($40 while the Z80 is between a YM2612 address and
     * its data), DE' = $4000, C' = the wait */
    case 0x00C0: T(19); zp.a = rd(zp.iy + 2); GO(0x00C3);   /* ld a,(iy+2) */
    case 0x00C3: T(19); zp.b = rd(zp.iy + 3); GO(0x00C6);   /* ld b,(iy+3) */
    case 0x00C6: T(7); zp.a = sub8(0x80); GO(0x00C8);   /* sub $80 */
    case 0x00C8: T(10); GO(!FLAG(FC) ? 0x00CC : 0x00CB);   /* jp nc,$00CC */
    case 0x00CB: T(4); zp.b = dec8(zp.b); GO(0x00CC);   /* dec b */
    case 0x00CC: T(4); zp.c = zp.a; GO(0x00CD);   /* ld c,a */
    case 0x00CD: T(4); exx(); GO(0x00CE);   /* exx */
    case 0x00CE: T(7); zp.a = 0x80; GO(0x00D0);   /* ld a,$80 */
    case 0x00D0: T(13); wr(0x1F2A, zp.a); GO(0x00D3);   /* ld ($1F2A),a */
    case 0x00D3: T(20); zp.ix = word(0x0000); GO(0x00D7);   /* ld ix,($0000) */
    case 0x00D7: T(20); zp.ix = word(0x0000); GO(0x00DB);   /* ld ix,($0000) */
    case 0x00DB: T(4); ex_af(); GO(0x00DC);   /* ex af,af' */
    case 0x00DC: T(10); set_hl(0x4002); GO(0x00DF);   /* ld hl,$4002 */
    case 0x00DF: T(10); wr(HL, 0xB6); GO(0x00E1);   /* ld (hl),$B6 */
    case 0x00E1: T(6); set_hl((uint16_t)(HL + 1)); GO(0x00E2);   /* inc hl */
    case 0x00E2: T(7); wr(HL, zp.a); GO(0x00E3);   /* ld (hl),a */
    case 0x00E3: T(20); zp.ix = word(0x0000); GO(0x00E7);   /* ld ix,($0000) */
    case 0x00E7: T(20); zp.ix = word(0x0000); GO(0x00EB);   /* ld ix,($0000) */
    case 0x00EB: T(10); set_hl(0x4000); GO(0x00EE);   /* ld hl,$4000 */
    case 0x00EE: T(10); wr(HL, 0x28); GO(0x00F0);   /* ld (hl),$28 */
    case 0x00F0: T(6); set_hl((uint16_t)(HL + 1)); GO(0x00F1);   /* inc hl */
    case 0x00F1: T(10); wr(HL, 0x06); GO(0x00F3);   /* ld (hl),$06 */
    case 0x00F3: T(20); zp.ix = word(0x0000); GO(0x00F7);   /* ld ix,($0000) */
    case 0x00F7: T(20); zp.ix = word(0x0000); GO(0x00FB);   /* ld ix,($0000) */
    case 0x00FB: T(6); set_hl((uint16_t)(HL - 1)); GO(0x00FC);   /* dec hl */
    case 0x00FC: T(10); wr(HL, 0x2B); GO(0x00FE);   /* ld (hl),$2B */
    case 0x00FE: T(6); set_hl((uint16_t)(HL + 1)); GO(0x00FF);   /* inc hl */
    case 0x00FF: T(10); wr(HL, 0x80); GO(0x0101);   /* ld (hl),$80 */
    case 0x0101: T(10); set_hl(0x1F2A); GO(0x0104);   /* ld hl,$1F2A */
    case 0x0104: T(10); set_de(0x4000); GO(0x0107);   /* ld de,$4000 */
    case 0x0107: T(13); zp.a = rd(0x1FE0); GO(0x010A);   /* ld a,($1FE0) */
    case 0x010A: T(4); zp.c = zp.a; GO(0x010B);   /* ld c,a */
    case 0x010B: T(4); exx(); GO(0x010C);   /* exx */

    /* the source address on the stack ($1FE4, SP is a data pointer from here), the ring's
     * read position $1FE2 = $0C00, the level $80 in A' */
    case 0x010C: T(10); zp.sp = 0x1FE6; GO(0x010F);   /* ld sp,$1FE6 */
    case 0x010F: T(11); push(HL); GO(0x0110);   /* push hl */
    case 0x0110: T(10); set_hl(0x0C00); GO(0x0113);   /* ld hl,$0C00 */
    case 0x0113: T(16); wr_word(0x1FE2, HL); GO(0x0116);   /* ld ($1FE2),hl */
    case 0x0116: T(7); zp.a = 0x80; GO(0x0118);   /* ld a,$80 */
    case 0x0118: T(4); ex_af(); GO(0x0119);   /* ex af,af' */
    case 0x0119: T(4); xor8(zp.a); GO(0x011A);   /* xor a */
    case 0x011A: T(13); wr(0x1F2A, zp.a); GO(0x011D);   /* ld ($1F2A),a */
    case 0x011D: T(10); GO(0x017C);   /* jp $017C */

    /* a byte from the ring, two levels, the level plus $0B00[byte] to the DAC, the wait,
     * the level plus $0A00[byte] (to the DAC at $016B). Between them, two bytes to the ring
     * when it is empty (once $1FFF is clear), or when it holds 128 bytes or fewer and $1FFF
     * is clear, fuller, a read through IY that only takes time */
    case 0x0120: T(16); set_hl(word(0x1FE2)); GO(0x0123);   /* ld hl,($1FE2) */
    case 0x0123: T(4); zp.d = zp.h; GO(0x0124);   /* ld d,h */
    case 0x0124: T(4); zp.a = zp.l; GO(0x0125);   /* ld a,l */
    case 0x0125: T(4); zp.a = inc8(zp.a); GO(0x0126);   /* inc a */
    case 0x0126: T(13); wr(0x1FE2, zp.a); GO(0x0129);   /* ld ($1FE2),a */
    case 0x0129: T(4); ex_af(); GO(0x012A);   /* ex af,af' */
    case 0x012A: T(7); zp.l = rd(HL); GO(0x012B);   /* ld l,(hl) */
    case 0x012B: T(4); zp.h = dec8(zp.h); GO(0x012C);   /* dec h */
    case 0x012C: T(4); exx(); GO(0x012D);   /* exx */
    case 0x012D: T(7); wr(HL, zp.d); GO(0x012E);   /* ld (hl),d */
    case 0x012E: T(4); exx(); GO(0x012F);   /* exx */
    case 0x012F: T(7); zp.a = add8(rd(HL)); GO(0x0130);   /* add a,(hl) */
    case 0x0130: T(4); exx(); GO(0x0131);   /* exx */
    case 0x0131: T(4); ex_de_hl(); GO(0x0132);   /* ex de,hl */
    case 0x0132: T(7); wr(HL, zp.e); GO(0x0133);   /* ld (hl),e */
    case 0x0133: T(4); ex_de_hl(); GO(0x0134);   /* ex de,hl */
    case 0x0134: T(13); wr(0x4001, zp.a); GO(0x0137);   /* ld ($4001),a */
    case 0x0137: T(7); wr(HL, zp.e); GO(0x0138);   /* ld (hl),e */
    case 0x0138: T(4); GO(0x0139);   /* nop */
    case 0x0139: T(4); zp.b = zp.c; GO(0x013A);   /* ld b,c */
    case 0x013A: if (--zp.b) { T(13); GO(0x013A); } T(8); GO(0x013C);   /* djnz $013A */
    case 0x013C: T(4); exx(); GO(0x013D);   /* exx */
    case 0x013D: T(4); zp.h = dec8(zp.h); GO(0x013E);   /* dec h */
    case 0x013E: T(7); zp.a = add8(rd(HL)); GO(0x013F);   /* add a,(hl) */
    case 0x013F: T(4); ex_af(); GO(0x0140);   /* ex af,af' */
    case 0x0140: T(4); sub8(zp.e); GO(0x0141);   /* cp e */
    case 0x0141: if (FLAG(FZ)) { T(12); GO(0x0156); } T(7); GO(0x0143);   /* jr z,$0156 */
    case 0x0143: T(10); GO(FLAG(FS) ? 0x015F : 0x0146);   /* jp m,$015F */
    case 0x0146: T(19); zp.a = rd(zp.iy); GO(0x0149);   /* ld a,(iy+0) */
    case 0x0149: T(10); zp.iy++; GO(0x014B);   /* inc iy */
    case 0x014B: T(4); GO(0x014C);   /* nop */
    case 0x014C: T(4); GO(0x014D);   /* nop */
    case 0x014D: T(10); zp.iy++; GO(0x014F);   /* inc iy */
    case 0x014F: T(10); zp.iy++; GO(0x0151);   /* inc iy */
    case 0x0151: T(10); zp.iy++; GO(0x0153);   /* inc iy */
    case 0x0153: T(10); GO(0x016B);   /* jp $016B */
    case 0x0156: T(13); zp.a = rd(0x1FFF); GO(0x0159);   /* ld a,($1FFF) */
    case 0x0159: T(4); or8(zp.a); GO(0x015A);   /* or a */
    case 0x015A: if (FLAG(FZ)) { T(12); GO(0x0165); } T(7); GO(0x015C);   /* jr z,$0165 */
    case 0x015C: T(10); GO(0x0156);   /* jp $0156 */
    case 0x015F: T(13); zp.a = rd(0x1FFF); GO(0x0162);   /* ld a,($1FFF) */
    case 0x0162: T(4); or8(zp.a); GO(0x0163);   /* or a */
    case 0x0163: if (!FLAG(FZ)) { T(12); GO(0x014B); } T(7); GO(0x0165);   /* jr nz,$014B */
    case 0x0165: T(10); set_hl(pop()); GO(0x0166);   /* pop hl */
    case 0x0166: T(16); ldi(); GO(0x0168);   /* ldi */
    case 0x0168: T(16); ldi(); GO(0x016A);   /* ldi */
    case 0x016A: T(11); push(HL); GO(0x016B);   /* push hl */
    case 0x016B: T(4); exx(); GO(0x016C);   /* exx */
    case 0x016C: T(7); wr(HL, zp.d); GO(0x016D);   /* ld (hl),d */
    case 0x016D: T(4); exx(); GO(0x016E);   /* exx */
    case 0x016E: T(4); ex_af(); GO(0x016F);   /* ex af,af' */
    case 0x016F: T(4); exx(); GO(0x0170);   /* exx */
    case 0x0170: T(4); ex_de_hl(); GO(0x0171);   /* ex de,hl */
    case 0x0171: T(7); wr(HL, zp.e); GO(0x0172);   /* ld (hl),e */
    case 0x0172: T(4); ex_de_hl(); GO(0x0173);   /* ex de,hl */
    case 0x0173: T(13); wr(0x4001, zp.a); GO(0x0176);   /* ld ($4001),a */
    case 0x0176: T(7); wr(HL, zp.e); GO(0x0177);   /* ld (hl),e */
    case 0x0177: T(4); zp.b = zp.c; GO(0x0178);   /* ld b,c */
    case 0x0178: if (--zp.b) { T(13); GO(0x0178); } T(8); GO(0x017A);   /* djnz $0178 */
    case 0x017A: T(4); exx(); GO(0x017B);   /* exx */
    case 0x017B: T(4); ex_af(); GO(0x017C);   /* ex af,af' */

    /* the next byte, until the count runs out or a request comes */
    case 0x017C: T(4); zp.a = zp.b; GO(0x017D);   /* ld a,b */
    case 0x017D: T(4); or8(zp.a); GO(0x017E);   /* or a */
    case 0x017E: T(10); GO(FLAG(FS) ? 0x018F : 0x0181);   /* jp m,$018F */
    case 0x0181: T(4); or8(zp.c); GO(0x0182);   /* or c */
    case 0x0182: T(10); GO(FLAG(FZ) ? 0x0192 : 0x0185);   /* jp z,$0192 */
    case 0x0185: T(13); zp.a = rd(0x1FFE); GO(0x0188);   /* ld a,($1FFE) */
    case 0x0188: T(4); or8(zp.a); GO(0x0189);   /* or a */
    case 0x0189: T(10); GO(FLAG(FZ) ? 0x0120 : 0x018C);   /* jp z,$0120 */
    case 0x018C: T(10); GO(0x0064);   /* jp $0064 */

    /* the source spent, E (the write position) less the byte copied past its end, if there was
     * one (C = $FF), the ring played out to it */
    case 0x018F: T(4); GO(0x0190);   /* nop */
    case 0x0190: T(10); zp.iy++; GO(0x0192);   /* inc iy */
    case 0x0192: T(7); zp.a = 0x00; GO(0x0194);   /* ld a,$00 */
    case 0x0194: T(4); GO(0x0195);   /* nop */
    case 0x0195: T(4); GO(0x0196);   /* nop */
    case 0x0196: T(4); zp.a = zp.e; GO(0x0197);   /* ld a,e */
    case 0x0197: T(4); zp.a = add8(zp.c); GO(0x0198);   /* add a,c */
    case 0x0198: T(4); zp.e = zp.a; GO(0x0199);   /* ld e,a */
    case 0x0199: T(16); set_hl(word(0x1FE2)); GO(0x019C);   /* ld hl,($1FE2) */
    case 0x019C: T(4); zp.d = zp.h; GO(0x019D);   /* ld d,h */
    case 0x019D: T(4); zp.a = zp.l; GO(0x019E);   /* ld a,l */
    case 0x019E: T(4); zp.a = inc8(zp.a); GO(0x019F);   /* inc a */
    case 0x019F: T(13); wr(0x1FE2, zp.a); GO(0x01A2);   /* ld ($1FE2),a */
    case 0x01A2: T(4); ex_af(); GO(0x01A3);   /* ex af,af' */
    case 0x01A3: T(7); zp.l = rd(HL); GO(0x01A4);   /* ld l,(hl) */
    case 0x01A4: T(4); zp.h = dec8(zp.h); GO(0x01A5);   /* dec h */
    case 0x01A5: T(4); exx(); GO(0x01A6);   /* exx */
    case 0x01A6: T(7); wr(HL, zp.d); GO(0x01A7);   /* ld (hl),d */
    case 0x01A7: T(4); exx(); GO(0x01A8);   /* exx */
    case 0x01A8: T(7); zp.a = add8(rd(HL)); GO(0x01A9);   /* add a,(hl) */
    case 0x01A9: T(4); exx(); GO(0x01AA);   /* exx */
    case 0x01AA: T(4); ex_de_hl(); GO(0x01AB);   /* ex de,hl */
    case 0x01AB: T(7); wr(HL, zp.e); GO(0x01AC);   /* ld (hl),e */
    case 0x01AC: T(4); ex_de_hl(); GO(0x01AD);   /* ex de,hl */
    case 0x01AD: T(13); wr(0x4001, zp.a); GO(0x01B0);   /* ld ($4001),a */
    case 0x01B0: T(7); wr(HL, zp.e); GO(0x01B1);   /* ld (hl),e */
    case 0x01B1: T(4); GO(0x01B2);   /* nop */
    case 0x01B2: T(4); zp.b = zp.c; GO(0x01B3);   /* ld b,c */
    case 0x01B3: if (--zp.b) { T(13); GO(0x01B3); } T(8); GO(0x01B5);   /* djnz $01B3 */
    case 0x01B5: T(4); exx(); GO(0x01B6);   /* exx */
    case 0x01B6: T(4); zp.h = dec8(zp.h); GO(0x01B7);   /* dec h */
    case 0x01B7: T(7); zp.a = add8(rd(HL)); GO(0x01B8);   /* add a,(hl) */
    case 0x01B8: T(4); ex_af(); GO(0x01B9);   /* ex af,af' */
    case 0x01B9: T(4); GO(0x01BA);   /* nop */
    case 0x01BA: T(4); GO(0x01BB);   /* nop */
    case 0x01BB: T(10); zp.iy++; GO(0x01BD);   /* inc iy */
    case 0x01BD: T(10); zp.iy++; GO(0x01BF);   /* inc iy */
    case 0x01BF: T(10); zp.iy++; GO(0x01C1);   /* inc iy */
    case 0x01C1: T(10); zp.iy++; GO(0x01C3);   /* inc iy */
    case 0x01C3: T(10); zp.iy++; GO(0x01C5);   /* inc iy */
    case 0x01C5: T(10); zp.iy++; GO(0x01C7);   /* inc iy */
    case 0x01C7: T(10); zp.iy++; GO(0x01C9);   /* inc iy */
    case 0x01C9: T(10); zp.iy++; GO(0x01CB);   /* inc iy */
    case 0x01CB: T(10); zp.iy++; GO(0x01CD);   /* inc iy */
    case 0x01CD: T(4); exx(); GO(0x01CE);   /* exx */
    case 0x01CE: T(7); wr(HL, zp.d); GO(0x01CF);   /* ld (hl),d */
    case 0x01CF: T(4); exx(); GO(0x01D0);   /* exx */
    case 0x01D0: T(4); ex_af(); GO(0x01D1);   /* ex af,af' */
    case 0x01D1: T(4); exx(); GO(0x01D2);   /* exx */
    case 0x01D2: T(4); ex_de_hl(); GO(0x01D3);   /* ex de,hl */
    case 0x01D3: T(7); wr(HL, zp.e); GO(0x01D4);   /* ld (hl),e */
    case 0x01D4: T(4); ex_de_hl(); GO(0x01D5);   /* ex de,hl */
    case 0x01D5: T(13); wr(0x4001, zp.a); GO(0x01D8);   /* ld ($4001),a */
    case 0x01D8: T(7); wr(HL, zp.e); GO(0x01D9);   /* ld (hl),e */
    case 0x01D9: T(4); zp.b = zp.c; GO(0x01DA);   /* ld b,c */
    case 0x01DA: if (--zp.b) { T(13); GO(0x01DA); } T(8); GO(0x01DC);   /* djnz $01DA */
    case 0x01DC: T(4); exx(); GO(0x01DD);   /* exx */
    case 0x01DD: T(4); ex_af(); GO(0x01DE);   /* ex af,af' */
    case 0x01DE: T(4); GO(0x01DF);   /* nop */
    case 0x01DF: T(4); GO(0x01E0);   /* nop */
    case 0x01E0: T(10); zp.iy++; GO(0x01E2);   /* inc iy */
    case 0x01E2: T(4); sub8(zp.e); GO(0x01E3);   /* cp e */
    case 0x01E3: T(10); GO(FLAG(FZ) ? 0x06CE : 0x01E6);   /* jp z,$06CE */
    case 0x01E6: T(13); zp.a = rd(0x1FFE); GO(0x01E9);   /* ld a,($1FFE) */
    case 0x01E9: T(4); or8(zp.a); GO(0x01EA);   /* or a */
    case 0x01EA: T(10); GO(FLAG(FZ) ? 0x0199 : 0x01ED);   /* jp z,$0199 */
    case 0x01ED: T(10); GO(0x0064);   /* jp $0064 */

    /* two slots, two headers the 68k wrote ($1F80, $1FA0), their rings at $0D00 and $0C00,
     * their levels and read positions at $1FC0 / $1FC4 (popped as AF, HL), their sources at
     * $1F90 / $1FB0 (flags, write position, bank, address, count). Each output is the table
     * at $0800 indexed by the two levels' sum */
    case 0x01F0: T(4); xor8(zp.a); GO(0x01F1);   /* xor a */
    case 0x01F1: T(13); wr(0x1FFE, zp.a); GO(0x01F4);   /* ld ($1FFE),a */
    case 0x01F4: T(13); zp.a = rd(0x1FFB); GO(0x01F7);   /* ld a,($1FFB) */
    case 0x01F7: T(13); wr(0x1FFC, zp.a); GO(0x01FA);   /* ld ($1FFC),a */
    case 0x01FA: T(10); set_hl(0x4002); GO(0x01FD);   /* ld hl,$4002 */
    case 0x01FD: T(10); wr(HL, 0xB6); GO(0x01FF);   /* ld (hl),$B6 */
    case 0x01FF: T(4); zp.l = inc8(zp.l); GO(0x0200);   /* inc l */
    case 0x0200: T(10); wr(HL, 0xC0); GO(0x0202);   /* ld (hl),$C0 */
    case 0x0202: T(20); zp.ix = word(0x0000); GO(0x0206);   /* ld ix,($0000) */
    case 0x0206: T(20); zp.ix = word(0x0000); GO(0x020A);   /* ld ix,($0000) */
    case 0x020A: T(10); set_hl(0x4000); GO(0x020D);   /* ld hl,$4000 */
    case 0x020D: T(10); wr(HL, 0x28); GO(0x020F);   /* ld (hl),$28 */
    case 0x020F: T(4); zp.l = inc8(zp.l); GO(0x0210);   /* inc l */
    case 0x0210: T(10); wr(HL, 0x06); GO(0x0212);   /* ld (hl),$06 */
    case 0x0212: T(4); zp.l = dec8(zp.l); GO(0x0213);   /* dec l */
    case 0x0213: T(20); zp.ix = word(0x0000); GO(0x0217);   /* ld ix,($0000) */
    case 0x0217: T(20); zp.ix = word(0x0000); GO(0x021B);   /* ld ix,($0000) */
    case 0x021B: T(10); wr(HL, 0x2B); GO(0x021D);   /* ld (hl),$2B */
    case 0x021D: T(4); zp.l = inc8(zp.l); GO(0x021E);   /* inc l */
    case 0x021E: T(10); wr(HL, 0x80); GO(0x0220);   /* ld (hl),$80 */
    case 0x0220: T(4); zp.l = dec8(zp.l); GO(0x0221);   /* dec l */
    case 0x0221: T(10); set_hl(0x0D00); GO(0x0224);   /* ld hl,$0D00 */
    case 0x0224: T(16); wr_word(0x1FC2, HL); GO(0x0227);   /* ld ($1FC2),hl */
    case 0x0227: T(16); wr_word(0x1F92, HL); GO(0x022A);   /* ld ($1F92),hl */
    case 0x022A: T(10); set_hl(0x0C00); GO(0x022D);   /* ld hl,$0C00 */
    case 0x022D: T(16); wr_word(0x1FC6, HL); GO(0x0230);   /* ld ($1FC6),hl */
    case 0x0230: T(16); wr_word(0x1FB2, HL); GO(0x0233);   /* ld ($1FB2),hl */
    case 0x0233: T(7); zp.a = 0x80; GO(0x0235);   /* ld a,$80 */
    case 0x0235: T(13); wr(0x1FC1, zp.a); GO(0x0238);   /* ld ($1FC1),a */
    case 0x0238: T(13); wr(0x1FC5, zp.a); GO(0x023B);   /* ld ($1FC5),a */
    case 0x023B: T(4); xor8(zp.a); GO(0x023C);   /* xor a */
    case 0x023C: T(13); wr(0x1FC0, zp.a); GO(0x023F);   /* ld ($1FC0),a */
    case 0x023F: T(13); wr(0x1FC4, zp.a); GO(0x0242);   /* ld ($1FC4),a */
    case 0x0242: T(13); wr(0x1F90, zp.a); GO(0x0245);   /* ld ($1F90),a */
    case 0x0245: T(13); wr(0x1FB0, zp.a); GO(0x0248);   /* ld ($1FB0),a */
    case 0x0248: T(13); wr(0x1F2A, zp.a); GO(0x024B);   /* ld ($1F2A),a */
    case 0x024B: T(10); set_hl(0x1F2A); GO(0x024E);   /* ld hl,$1F2A */
    case 0x024E: T(10); set_de(0x4000); GO(0x0251);   /* ld de,$4000 */
    case 0x0251: T(10); set_bc(0x4001); GO(0x0254);   /* ld bc,$4001 */
    case 0x0254: T(4); exx(); GO(0x0255);   /* exx */
    case 0x0255: T(10); GO(0x028E);   /* jp $028E */
    case 0x0258: T(10); set_hl(pop()); GO(0x0259);   /* pop hl */
    case 0x0259: T(4); zp.a = zp.l; GO(0x025A);   /* ld a,l */
    case 0x025A: T(4); ex_af(); GO(0x025B);   /* ex af,af' */
    case 0x025B: T(7); zp.c = 0x80; GO(0x025D);   /* ld c,$80 */
    case 0x025D: T(15); zp.ix = add16(zp.ix, BC); GO(0x025F);   /* add ix,bc */
    case 0x025F: T(15); zp.iy = add16(zp.iy, BC); GO(0x0261);   /* add iy,bc */
    case 0x0261: T(4); GO(0x0262);   /* nop */
    case 0x0262: T(4); GO(0x0263);   /* nop */
    case 0x0263: T(7); zp.a = 0x00; GO(0x0265);   /* ld a,$00 */
    case 0x0265: T(20); set_de(word(0x0000)); GO(0x0269);   /* ld de,($0000) */
    case 0x0269: T(20); set_de(word(0x0000)); GO(0x026D);   /* ld de,($0000) */
    case 0x026D: T(10); GO(0x02B4);   /* jp $02B4 */
    case 0x0270: T(10); set_hl(pop()); GO(0x0271);   /* pop hl */
    case 0x0271: T(7); zp.c = 0x80; GO(0x0273);   /* ld c,$80 */
    case 0x0273: T(15); zp.ix = add16(zp.ix, BC); GO(0x0275);   /* add ix,bc */
    case 0x0275: T(15); zp.iy = add16(zp.iy, BC); GO(0x0277);   /* add iy,bc */
    case 0x0277: T(4); GO(0x0278);   /* nop */
    case 0x0278: T(10); set_de(0x0000); GO(0x027B);   /* ld de,$0000 */
    case 0x027B: T(20); set_de(word(0x0000)); GO(0x027F);   /* ld de,($0000) */
    case 0x027F: T(20); set_de(word(0x0000)); GO(0x0283);   /* ld de,($0000) */
    case 0x0283: T(20); set_de(word(0x0000)); GO(0x0287);   /* ld de,($0000) */
    case 0x0287: T(20); set_de(word(0x0000)); GO(0x028B);   /* ld de,($0000) */
    case 0x028B: T(10); GO(0x02D8);   /* jp $02D8 */

    /* the mixer, slot A's ring refilled in this half, the two first levels (each plus
     * $0B00[byte]) to the DAC, slot B's flag cleared when its ring is empty */
    case 0x028E: T(7); zp.b = 0x00; GO(0x0290);   /* ld b,$00 */
    case 0x0290: T(14); zp.ix = 0x0800; GO(0x0294);   /* ld ix,$0800 */
    case 0x0294: T(14); zp.iy = 0x0800; GO(0x0298);   /* ld iy,$0800 */
    case 0x0298: T(10); zp.sp = 0x1FC0; GO(0x029B);   /* ld sp,$1FC0 */
    case 0x029B: T(10); set_af(pop()); GO(0x029C);   /* pop af */
    case 0x029C: if (!FLAG(FC)) { T(12); GO(0x0258); } T(7); GO(0x029E);   /* jr nc,$0258 */
    case 0x029E: T(10); set_hl(pop()); GO(0x029F);   /* pop hl */
    case 0x029F: T(4); zp.d = zp.l; GO(0x02A0);   /* ld d,l */
    case 0x02A0: T(4); zp.d = inc8(zp.d); GO(0x02A1);   /* inc d */
    case 0x02A1: T(7); zp.l = rd(HL); GO(0x02A2);   /* ld l,(hl) */
    case 0x02A2: T(7); zp.h = 0x0B; GO(0x02A4);   /* ld h,$0B */
    case 0x02A4: T(7); zp.a = add8(rd(HL)); GO(0x02A5);   /* add a,(hl) */
    case 0x02A5: T(4); zp.c = zp.a; GO(0x02A6);   /* ld c,a */
    case 0x02A6: T(15); zp.ix = add16(zp.ix, BC); GO(0x02A8);   /* add ix,bc */
    case 0x02A8: T(4); zp.h = dec8(zp.h); GO(0x02A9);   /* dec h */
    case 0x02A9: T(7); zp.a = add8(rd(HL)); GO(0x02AA);   /* add a,(hl) */
    case 0x02AA: T(4); zp.c = zp.a; GO(0x02AB);   /* ld c,a */
    case 0x02AB: T(15); zp.iy = add16(zp.iy, BC); GO(0x02AD);   /* add iy,bc */
    case 0x02AD: T(4); zp.e = zp.a; GO(0x02AE);   /* ld e,a */
    case 0x02AE: T(20); wr_word(0x1FC1, DE); GO(0x02B2);   /* ld ($1FC1),de */
    case 0x02B2: T(4); zp.a = zp.d; GO(0x02B3);   /* ld a,d */
    case 0x02B3: T(4); ex_af(); GO(0x02B4);   /* ex af,af' */
    case 0x02B4: T(10); set_af(pop()); GO(0x02B5);   /* pop af */
    case 0x02B5: if (!FLAG(FC)) { T(12); GO(0x0270); } T(7); GO(0x02B7);   /* jr nc,$0270 */
    case 0x02B7: T(10); set_hl(pop()); GO(0x02B8);   /* pop hl */
    case 0x02B8: T(4); zp.d = zp.l; GO(0x02B9);   /* ld d,l */
    case 0x02B9: T(4); zp.d = inc8(zp.d); GO(0x02BA);   /* inc d */
    case 0x02BA: T(7); zp.l = rd(HL); GO(0x02BB);   /* ld l,(hl) */
    case 0x02BB: T(4); zp.h = dec8(zp.h); GO(0x02BC);   /* dec h */
    case 0x02BC: T(7); zp.a = add8(rd(HL)); GO(0x02BD);   /* add a,(hl) */
    case 0x02BD: T(4); zp.c = zp.a; GO(0x02BE);   /* ld c,a */
    case 0x02BE: T(15); zp.ix = add16(zp.ix, BC); GO(0x02C0);   /* add ix,bc */
    case 0x02C0: T(4); zp.h = dec8(zp.h); GO(0x02C1);   /* dec h */
    case 0x02C1: T(7); zp.a = add8(rd(HL)); GO(0x02C2);   /* add a,(hl) */
    case 0x02C2: T(4); zp.c = zp.a; GO(0x02C3);   /* ld c,a */
    case 0x02C3: T(15); zp.iy = add16(zp.iy, BC); GO(0x02C5);   /* add iy,bc */
    case 0x02C5: T(4); zp.e = zp.a; GO(0x02C6);   /* ld e,a */
    case 0x02C6: T(20); wr_word(0x1FC5, DE); GO(0x02CA);   /* ld ($1FC5),de */
    case 0x02CA: T(13); zp.a = rd(0x1FB2); GO(0x02CD);   /* ld a,($1FB2) */
    case 0x02CD: T(4); zp.a = sub8(zp.d); GO(0x02CE);   /* sub d */
    case 0x02CE: if (FLAG(FZ)) { T(12); GO(0x02D5); } T(7); GO(0x02D0);   /* jr z,$02D5 */
    case 0x02D0: T(4); GO(0x02D1);   /* nop */
    case 0x02D1: T(4); GO(0x02D2);   /* nop */
    case 0x02D2: T(10); GO(0x02D8);   /* jp $02D8 */
    case 0x02D5: T(13); wr(0x1FC4, zp.a); GO(0x02D8);   /* ld ($1FC4),a */
    case 0x02D8: T(4); exx(); GO(0x02D9);   /* exx */
    case 0x02D9: T(7); wr(HL, zp.d); GO(0x02DA);   /* ld (hl),d */
    case 0x02DA: T(19); zp.a = rd(zp.ix); GO(0x02DD);   /* ld a,(ix+0) */
    case 0x02DD: T(4); ex_de_hl(); GO(0x02DE);   /* ex de,hl */
    case 0x02DE: T(7); wr(HL, zp.e); GO(0x02DF);   /* ld (hl),e */
    case 0x02DF: T(4); ex_de_hl(); GO(0x02E0);   /* ex de,hl */
    case 0x02E0: T(7); wr(BC, zp.a); GO(0x02E1);   /* ld (bc),a */
    case 0x02E1: T(7); wr(HL, zp.e); GO(0x02E2);   /* ld (hl),e */
    case 0x02E2: T(4); exx(); GO(0x02E3);   /* exx */

    /* slot A, four bytes to its ring when it holds 64 or fewer (once $1FFF is clear),
     * otherwise, or when the slot is idle or spent, loads that only take time. A new header
     * ($1F86 bit 7) starts it again at $044E. Then the two second levels (plus $0A00[byte])
     * to the DAC, and a request ends the mixing */
    case 0x02E3: T(10); zp.sp = 0x1F90; GO(0x02E6);   /* ld sp,$1F90 */
    case 0x02E6: T(10); set_af(pop()); GO(0x02E7);   /* pop af */
    case 0x02E7: T(10); GO(!FLAG(FC) ? 0x03DF : 0x02EA);   /* jp nc,$03DF */
    case 0x02EA: T(10); set_de(pop()); GO(0x02EB);   /* pop de */
    case 0x02EB: T(4); ex_af(); GO(0x02EC);   /* ex af,af' */
    case 0x02EC: T(4); zp.a = sub8(zp.e); GO(0x02ED);   /* sub e */
    case 0x02ED: T(10); GO(!FLAG(FZ) ? 0x02FC : 0x02F0);   /* jp nz,$02FC */
    case 0x02F0: T(13); zp.a = rd(0x1FFF); GO(0x02F3);   /* ld a,($1FFF) */
    case 0x02F3: T(4); or8(zp.a); GO(0x02F4);   /* or a */
    case 0x02F4: T(10); GO(!FLAG(FZ) ? 0x02F0 : 0x02F7);   /* jp nz,$02F0 */
    case 0x02F7: T(7); zp.a = 0x00; GO(0x02F9);   /* ld a,$00 */
    case 0x02F9: T(10); GO(0x0308);   /* jp $0308 */
    case 0x02FC: T(7); sub8(0xC0); GO(0x02FE);   /* cp $C0 */
    case 0x02FE: T(10); GO(FLAG(FC) ? 0x0395 : 0x0301);   /* jp c,$0395 */
    case 0x0301: T(13); zp.a = rd(0x1FFF); GO(0x0304);   /* ld a,($1FFF) */
    case 0x0304: T(4); or8(zp.a); GO(0x0305);   /* or a */
    case 0x0305: T(10); GO(!FLAG(FZ) ? 0x039C : 0x0308);   /* jp nz,$039C */
    case 0x0308: T(10); set_hl(0x6000); GO(0x030B);   /* ld hl,$6000 */
    case 0x030B: T(10); set_bc(pop()); GO(0x030C);   /* pop bc */
    case 0x030C: T(8); zp.b = rlc(zp.b); GO(0x030E);   /* rlc b */
    case 0x030E: T(7); wr(HL, zp.b); GO(0x030F);   /* ld (hl),b */
    case 0x030F: T(4); zp.a = zp.c; GO(0x0310);   /* ld a,c */
    case 0x0310: T(7); wr(HL, zp.a); GO(0x0311);   /* ld (hl),a */
    case 0x0311: T(4); rrca(); GO(0x0312);   /* rrca */
    case 0x0312: T(7); wr(HL, zp.a); GO(0x0313);   /* ld (hl),a */
    case 0x0313: T(4); rrca(); GO(0x0314);   /* rrca */
    case 0x0314: T(7); wr(HL, zp.a); GO(0x0315);   /* ld (hl),a */
    case 0x0315: T(4); rrca(); GO(0x0316);   /* rrca */
    case 0x0316: T(7); wr(HL, zp.a); GO(0x0317);   /* ld (hl),a */
    case 0x0317: T(4); rrca(); GO(0x0318);   /* rrca */
    case 0x0318: T(7); wr(HL, zp.a); GO(0x0319);   /* ld (hl),a */
    case 0x0319: T(4); rrca(); GO(0x031A);   /* rrca */
    case 0x031A: T(7); wr(HL, zp.a); GO(0x031B);   /* ld (hl),a */
    case 0x031B: T(4); rrca(); GO(0x031C);   /* rrca */
    case 0x031C: T(7); wr(HL, zp.a); GO(0x031D);   /* ld (hl),a */
    case 0x031D: T(4); rrca(); GO(0x031E);   /* rrca */
    case 0x031E: T(7); wr(HL, zp.a); GO(0x031F);   /* ld (hl),a */
    case 0x031F: T(10); set_hl(pop()); GO(0x0320);   /* pop hl */
    case 0x0320: T(10); set_bc(pop()); GO(0x0321);   /* pop bc */
    case 0x0321: T(16); ldi(); GO(0x0323);   /* ldi */
    case 0x0323: T(16); ldi(); GO(0x0325);   /* ldi */
    case 0x0325: T(16); ldi(); GO(0x0327);   /* ldi */
    case 0x0327: T(16); ldi(); GO(0x0329);   /* ldi */
    case 0x0329: T(10); GO(FLAG(FPV) ? 0x0339 : 0x032C);   /* jp pe,$0339 */
    case 0x032C: T(4); zp.a = zp.e; GO(0x032D);   /* ld a,e */
    case 0x032D: T(13); wr(0x1F92, zp.a); GO(0x0330);   /* ld ($1F92),a */
    case 0x0330: T(4); xor8(zp.a); GO(0x0331);   /* xor a */
    case 0x0331: T(13); wr(0x1F90, zp.a); GO(0x0334);   /* ld ($1F90),a */
    case 0x0334: T(7); zp.a = 0x00; GO(0x0336);   /* ld a,$00 */
    case 0x0336: T(4); GO(0x0337);   /* nop */
    case 0x0337: T(12); GO(0x0344);   /* jr $0344 */
    case 0x0339: T(4); zp.a = zp.b; GO(0x033A);   /* ld a,b */
    case 0x033A: T(4); or8(zp.a); GO(0x033B);   /* or a */
    case 0x033B: T(10); GO(FLAG(FS) ? 0x0368 : 0x033E);   /* jp m,$0368 */
    case 0x033E: T(11); push(BC); GO(0x033F);   /* push bc */
    case 0x033F: T(11); push(HL); GO(0x0340);   /* push hl */
    case 0x0340: T(4); zp.a = zp.e; GO(0x0341);   /* ld a,e */
    case 0x0341: T(13); wr(0x1F92, zp.a); GO(0x0344);   /* ld ($1F92),a */
    case 0x0344: T(4); exx(); GO(0x0345);   /* exx */
    case 0x0345: T(7); wr(HL, zp.d); GO(0x0346);   /* ld (hl),d */
    case 0x0346: T(19); zp.a = rd(zp.iy); GO(0x0349);   /* ld a,(iy+0) */
    case 0x0349: T(4); ex_de_hl(); GO(0x034A);   /* ex de,hl */
    case 0x034A: T(7); wr(HL, zp.e); GO(0x034B);   /* ld (hl),e */
    case 0x034B: T(4); ex_de_hl(); GO(0x034C);   /* ex de,hl */
    case 0x034C: T(7); wr(BC, zp.a); GO(0x034D);   /* ld (bc),a */
    case 0x034D: T(7); wr(HL, zp.e); GO(0x034E);   /* ld (hl),e */
    case 0x034E: T(4); exx(); GO(0x034F);   /* exx */
    case 0x034F: T(13); zp.a = rd(0x1FFE); GO(0x0352);   /* ld a,($1FFE) */
    case 0x0352: T(4); or8(zp.a); GO(0x0353);   /* or a */
    case 0x0353: T(10); GO(FLAG(FZ) ? 0x04C9 : 0x0356);   /* jp z,$04C9 */
    case 0x0356: T(4); ex_af(); GO(0x0357);   /* ex af,af' */
    case 0x0357: T(4); xor8(zp.a); GO(0x0358);   /* xor a */
    case 0x0358: T(13); wr(0x1F86, zp.a); GO(0x035B);   /* ld ($1F86),a */
    case 0x035B: T(13); wr(0x1FA6, zp.a); GO(0x035E);   /* ld ($1FA6),a */
    case 0x035E: T(13); wr(0x1F87, zp.a); GO(0x0361);   /* ld ($1F87),a */
    case 0x0361: T(13); wr(0x1FA7, zp.a); GO(0x0364);   /* ld ($1FA7),a */
    case 0x0364: T(4); ex_af(); GO(0x0365);   /* ex af,af' */
    case 0x0365: T(10); GO(0x0064);   /* jp $0064 */
    case 0x0368: T(4); zp.a = zp.e; GO(0x0369);   /* ld a,e */
    case 0x0369: T(4); zp.a = add8(zp.c); GO(0x036A);   /* add a,c */
    case 0x036A: T(13); wr(0x1F92, zp.a); GO(0x036D);   /* ld ($1F92),a */
    case 0x036D: T(4); xor8(zp.a); GO(0x036E);   /* xor a */
    case 0x036E: T(13); wr(0x1F90, zp.a); GO(0x0371);   /* ld ($1F90),a */
    case 0x0371: T(4); exx(); GO(0x0372);   /* exx */
    case 0x0372: T(7); wr(HL, zp.d); GO(0x0373);   /* ld (hl),d */
    case 0x0373: T(19); zp.a = rd(zp.iy); GO(0x0376);   /* ld a,(iy+0) */
    case 0x0376: T(4); ex_de_hl(); GO(0x0377);   /* ex de,hl */
    case 0x0377: T(7); wr(HL, zp.e); GO(0x0378);   /* ld (hl),e */
    case 0x0378: T(4); ex_de_hl(); GO(0x0379);   /* ex de,hl */
    case 0x0379: T(7); wr(BC, zp.a); GO(0x037A);   /* ld (bc),a */
    case 0x037A: T(7); wr(HL, zp.e); GO(0x037B);   /* ld (hl),e */
    case 0x037B: T(4); exx(); GO(0x037C);   /* exx */
    case 0x037C: T(13); zp.a = rd(0x1FFE); GO(0x037F);   /* ld a,($1FFE) */
    case 0x037F: T(4); or8(zp.a); GO(0x0380);   /* or a */
    case 0x0380: T(10); GO(FLAG(FZ) ? 0x04C9 : 0x0383);   /* jp z,$04C9 */
    case 0x0383: T(4); ex_af(); GO(0x0384);   /* ex af,af' */
    case 0x0384: T(4); xor8(zp.a); GO(0x0385);   /* xor a */
    case 0x0385: T(13); wr(0x1F86, zp.a); GO(0x0388);   /* ld ($1F86),a */
    case 0x0388: T(13); wr(0x1FA6, zp.a); GO(0x038B);   /* ld ($1FA6),a */
    case 0x038B: T(13); wr(0x1F87, zp.a); GO(0x038E);   /* ld ($1F87),a */
    case 0x038E: T(13); wr(0x1FA7, zp.a); GO(0x0391);   /* ld ($1FA7),a */
    case 0x0391: T(4); ex_af(); GO(0x0392);   /* ex af,af' */
    case 0x0392: T(10); GO(0x0064);   /* jp $0064 */
    case 0x0395: T(7); zp.a = 0x01; GO(0x0397);   /* ld a,$01 */
    case 0x0397: T(13); wr(0x1FC0, zp.a); GO(0x039A);   /* ld ($1FC0),a */
    case 0x039A: T(7); zp.a = 0x00; GO(0x039C);   /* ld a,$00 */
    case 0x039C: T(13); zp.a = rd(0x1F86); GO(0x039F);   /* ld a,($1F86) */
    case 0x039F: T(4); or8(zp.a); GO(0x03A0);   /* or a */
    case 0x03A0: T(10); GO(FLAG(FS) ? 0x03AB : 0x03A3);   /* jp m,$03AB */
    case 0x03A3: T(4); GO(0x03A4);   /* nop */
    case 0x03A4: T(7); zp.a = 0x00; GO(0x03A6);   /* ld a,$00 */
    case 0x03A6: T(10); set_bc(0x0000); GO(0x03A9);   /* ld bc,$0000 */
    case 0x03A9: T(12); GO(0x03B3);   /* jr $03B3 */
    case 0x03AB: T(7); zp.a = 0x40; GO(0x03AD);   /* ld a,$40 */
    case 0x03AD: T(13); wr(0x1F86, zp.a); GO(0x03B0);   /* ld ($1F86),a */
    case 0x03B0: T(13); wr(0x1F90, zp.a); GO(0x03B3);   /* ld ($1F90),a */
    case 0x03B3: T(4); GO(0x03B4);   /* nop */
    case 0x03B4: T(20); set_bc(word(0x0000)); GO(0x03B8);   /* ld bc,($0000) */
    case 0x03B8: T(20); set_bc(word(0x0000)); GO(0x03BC);   /* ld bc,($0000) */
    case 0x03BC: T(20); set_bc(word(0x0000)); GO(0x03C0);   /* ld bc,($0000) */
    case 0x03C0: T(20); set_bc(word(0x0000)); GO(0x03C4);   /* ld bc,($0000) */
    case 0x03C4: T(20); set_bc(word(0x0000)); GO(0x03C8);   /* ld bc,($0000) */
    case 0x03C8: T(20); set_bc(word(0x0000)); GO(0x03CC);   /* ld bc,($0000) */
    case 0x03CC: T(20); set_bc(word(0x0000)); GO(0x03D0);   /* ld bc,($0000) */
    case 0x03D0: T(20); set_bc(word(0x0000)); GO(0x03D4);   /* ld bc,($0000) */
    case 0x03D4: T(20); set_bc(word(0x0000)); GO(0x03D8);   /* ld bc,($0000) */
    case 0x03D8: T(20); set_bc(word(0x0000)); GO(0x03DC);   /* ld bc,($0000) */
    case 0x03DC: T(10); GO(0x0344);   /* jp $0344 */
    case 0x03DF: T(10); GO(FLAG(FZ) ? 0x044E : 0x03E2);   /* jp z,$044E */
    case 0x03E2: T(4); GO(0x03E3);   /* nop */
    case 0x03E3: T(4); GO(0x03E4);   /* nop */
    case 0x03E4: T(4); GO(0x03E5);   /* nop */
    case 0x03E5: T(10); set_bc(0x0000); GO(0x03E8);   /* ld bc,$0000 */
    case 0x03E8: T(20); set_bc(word(0x0000)); GO(0x03EC);   /* ld bc,($0000) */
    case 0x03EC: T(20); set_bc(word(0x0000)); GO(0x03F0);   /* ld bc,($0000) */
    case 0x03F0: T(13); zp.a = rd(0x1F86); GO(0x03F3);   /* ld a,($1F86) */
    case 0x03F3: T(4); or8(zp.a); GO(0x03F4);   /* or a */
    case 0x03F4: T(10); GO(FLAG(FS) ? 0x03AB : 0x03F7);   /* jp m,$03AB */
    case 0x03F7: T(10); GO(!FLAG(FZ) ? 0x040B : 0x03FA);   /* jp nz,$040B */
    case 0x03FA: T(4); GO(0x03FB);   /* nop */
    case 0x03FB: T(7); zp.a = 0x00; GO(0x03FD);   /* ld a,$00 */
    case 0x03FD: T(10); set_bc(0x0000); GO(0x0400);   /* ld bc,$0000 */
    case 0x0400: T(20); set_bc(word(0x0000)); GO(0x0404);   /* ld bc,($0000) */
    case 0x0404: T(20); set_bc(word(0x0000)); GO(0x0408);   /* ld bc,($0000) */
    case 0x0408: T(10); GO(0x0428);   /* jp $0428 */
    case 0x040B: T(10); set_de(pop()); GO(0x040C);   /* pop de */
    case 0x040C: T(4); ex_af(); GO(0x040D);   /* ex af,af' */
    case 0x040D: T(4); sub8(zp.e); GO(0x040E);   /* cp e */
    case 0x040E: T(10); GO(FLAG(FZ) ? 0x041E : 0x0411);   /* jp z,$041E */
    case 0x0411: T(7); zp.a = 0x00; GO(0x0413);   /* ld a,$00 */
    case 0x0413: T(20); set_bc(word(0x0000)); GO(0x0417);   /* ld bc,($0000) */
    case 0x0417: T(20); set_bc(word(0x0000)); GO(0x041B);   /* ld bc,($0000) */
    case 0x041B: T(10); GO(0x042F);   /* jp $042F */
    case 0x041E: T(4); xor8(zp.a); GO(0x041F);   /* xor a */
    case 0x041F: T(13); wr(0x1FC0, zp.a); GO(0x0422);   /* ld ($1FC0),a */
    case 0x0422: T(13); wr(0x1F86, zp.a); GO(0x0425);   /* ld ($1F86),a */
    case 0x0425: T(13); wr(0x1F87, zp.a); GO(0x0428);   /* ld ($1F87),a */
    case 0x0428: T(13); zp.a = rd(0x1FA6); GO(0x042B);   /* ld a,($1FA6) */
    case 0x042B: T(4); or8(zp.a); GO(0x042C);   /* or a */
    case 0x042C: T(10); GO(FLAG(FZ) ? 0x06CE : 0x042F);   /* jp z,$06CE */
    case 0x042F: T(4); GO(0x0430);   /* nop */
    case 0x0430: T(4); GO(0x0431);   /* nop */
    case 0x0431: T(4); GO(0x0432);   /* nop */
    case 0x0432: T(7); zp.a = 0x00; GO(0x0434);   /* ld a,$00 */
    case 0x0434: T(10); set_bc(0x0000); GO(0x0437);   /* ld bc,$0000 */
    case 0x0437: T(20); set_bc(word(0x0000)); GO(0x043B);   /* ld bc,($0000) */
    case 0x043B: T(20); set_bc(word(0x0000)); GO(0x043F);   /* ld bc,($0000) */
    case 0x043F: T(20); set_bc(word(0x0000)); GO(0x0443);   /* ld bc,($0000) */
    case 0x0443: T(20); set_bc(word(0x0000)); GO(0x0447);   /* ld bc,($0000) */
    case 0x0447: T(20); set_bc(word(0x0000)); GO(0x044B);   /* ld bc,($0000) */
    case 0x044B: T(10); GO(0x0344);   /* jp $0344 */

    /* slot A starts, its ring and level reset, its header ($1F80-$1F85) copied to
     * $1F94-$1F99 */
    case 0x044E: T(4); xor8(zp.a); GO(0x044F);   /* xor a */
    case 0x044F: T(13); wr(0x1FC0, zp.a); GO(0x0452);   /* ld ($1FC0),a */
    case 0x0452: T(13); wr(0x1FC2, zp.a); GO(0x0455);   /* ld ($1FC2),a */
    case 0x0455: T(13); wr(0x1F92, zp.a); GO(0x0458);   /* ld ($1F92),a */
    case 0x0458: T(7); zp.a = 0x80; GO(0x045A);   /* ld a,$80 */
    case 0x045A: T(13); wr(0x1FC1, zp.a); GO(0x045D);   /* ld ($1FC1),a */
    case 0x045D: T(7); zp.a = 0x01; GO(0x045F);   /* ld a,$01 */
    case 0x045F: T(13); wr(0x1F90, zp.a); GO(0x0462);   /* ld ($1F90),a */
    case 0x0462: T(13); wr(0x1F2A, zp.a); GO(0x0465);   /* ld ($1F2A),a */
    case 0x0465: T(13); zp.a = rd(0x1FFB); GO(0x0468);   /* ld a,($1FFB) */
    case 0x0468: T(13); wr(0x1FFC, zp.a); GO(0x046B);   /* ld ($1FFC),a */
    case 0x046B: T(10); zp.sp = 0x1F80; GO(0x046E);   /* ld sp,$1F80 */
    case 0x046E: T(10); set_hl(pop()); GO(0x046F);   /* pop hl */
    case 0x046F: T(10); set_de(pop()); GO(0x0470);   /* pop de */
    case 0x0470: T(10); set_bc(pop()); GO(0x0471);   /* pop bc */
    case 0x0471: T(10); zp.sp = 0x1F9A; GO(0x0474);   /* ld sp,$1F9A */
    case 0x0474: T(11); push(BC); GO(0x0475);   /* push bc */
    case 0x0475: T(11); push(DE); GO(0x0476);   /* push de */
    case 0x0476: T(11); push(HL); GO(0x0477);   /* push hl */
    case 0x0477: T(4); xor8(zp.a); GO(0x0478);   /* xor a */
    case 0x0478: T(13); wr(0x1F2A, zp.a); GO(0x047B);   /* ld ($1F2A),a */
    case 0x047B: T(4); GO(0x047C);   /* nop */
    case 0x047C: T(20); set_bc(word(0x0000)); GO(0x0480);   /* ld bc,($0000) */
    case 0x0480: T(20); set_bc(word(0x0000)); GO(0x0484);   /* ld bc,($0000) */
    case 0x0484: T(20); set_bc(word(0x0000)); GO(0x0488);   /* ld bc,($0000) */
    case 0x0488: T(20); set_bc(word(0x0000)); GO(0x048C);   /* ld bc,($0000) */
    case 0x048C: T(20); set_bc(word(0x0000)); GO(0x0490);   /* ld bc,($0000) */
    case 0x0490: T(10); GO(0x0344);   /* jp $0344 */

    /* the same with the slots swapped, slot B's ring refilled */
    case 0x0493: T(10); set_hl(pop()); GO(0x0494);   /* pop hl */
    case 0x0494: T(7); zp.c = 0x80; GO(0x0496);   /* ld c,$80 */
    case 0x0496: T(15); zp.ix = add16(zp.ix, BC); GO(0x0498);   /* add ix,bc */
    case 0x0498: T(15); zp.iy = add16(zp.iy, BC); GO(0x049A);   /* add iy,bc */
    case 0x049A: T(7); zp.a = 0x00; GO(0x049C);   /* ld a,$00 */
    case 0x049C: T(10); set_de(0x0000); GO(0x049F);   /* ld de,$0000 */
    case 0x049F: T(20); set_de(word(0x0000)); GO(0x04A3);   /* ld de,($0000) */
    case 0x04A3: T(20); set_de(word(0x0000)); GO(0x04A7);   /* ld de,($0000) */
    case 0x04A7: T(20); set_de(word(0x0000)); GO(0x04AB);   /* ld de,($0000) */
    case 0x04AB: T(20); set_de(word(0x0000)); GO(0x04AF);   /* ld de,($0000) */
    case 0x04AF: T(10); GO(0x04FB);   /* jp $04FB */
    case 0x04B2: T(10); set_hl(pop()); GO(0x04B3);   /* pop hl */
    case 0x04B3: T(4); zp.a = zp.l; GO(0x04B4);   /* ld a,l */
    case 0x04B4: T(4); ex_af(); GO(0x04B5);   /* ex af,af' */
    case 0x04B5: T(7); zp.c = 0x80; GO(0x04B7);   /* ld c,$80 */
    case 0x04B7: T(15); zp.ix = add16(zp.ix, BC); GO(0x04B9);   /* add ix,bc */
    case 0x04B9: T(15); zp.iy = add16(zp.iy, BC); GO(0x04BB);   /* add iy,bc */
    case 0x04BB: T(4); GO(0x04BC);   /* nop */
    case 0x04BC: T(4); GO(0x04BD);   /* nop */
    case 0x04BD: T(4); GO(0x04BE);   /* nop */
    case 0x04BE: T(20); set_de(word(0x0000)); GO(0x04C2);   /* ld de,($0000) */
    case 0x04C2: T(20); set_de(word(0x0000)); GO(0x04C6);   /* ld de,($0000) */
    case 0x04C6: T(10); GO(0x0513);   /* jp $0513 */
    case 0x04C9: T(7); zp.b = 0x00; GO(0x04CB);   /* ld b,$00 */
    case 0x04CB: T(14); zp.ix = 0x0800; GO(0x04CF);   /* ld ix,$0800 */
    case 0x04CF: T(14); zp.iy = 0x0800; GO(0x04D3);   /* ld iy,$0800 */
    case 0x04D3: T(10); zp.sp = 0x1FC0; GO(0x04D6);   /* ld sp,$1FC0 */
    case 0x04D6: T(10); set_af(pop()); GO(0x04D7);   /* pop af */
    case 0x04D7: if (!FLAG(FC)) { T(12); GO(0x0493); } T(7); GO(0x04D9);   /* jr nc,$0493 */
    case 0x04D9: T(10); set_hl(pop()); GO(0x04DA);   /* pop hl */
    case 0x04DA: T(4); zp.d = zp.l; GO(0x04DB);   /* ld d,l */
    case 0x04DB: T(4); zp.d = inc8(zp.d); GO(0x04DC);   /* inc d */
    case 0x04DC: T(7); zp.l = rd(HL); GO(0x04DD);   /* ld l,(hl) */
    case 0x04DD: T(7); zp.h = 0x0B; GO(0x04DF);   /* ld h,$0B */
    case 0x04DF: T(7); zp.a = add8(rd(HL)); GO(0x04E0);   /* add a,(hl) */
    case 0x04E0: T(4); zp.c = zp.a; GO(0x04E1);   /* ld c,a */
    case 0x04E1: T(15); zp.ix = add16(zp.ix, BC); GO(0x04E3);   /* add ix,bc */
    case 0x04E3: T(4); zp.h = dec8(zp.h); GO(0x04E4);   /* dec h */
    case 0x04E4: T(7); zp.a = add8(rd(HL)); GO(0x04E5);   /* add a,(hl) */
    case 0x04E5: T(4); zp.c = zp.a; GO(0x04E6);   /* ld c,a */
    case 0x04E6: T(15); zp.iy = add16(zp.iy, BC); GO(0x04E8);   /* add iy,bc */
    case 0x04E8: T(4); zp.e = zp.a; GO(0x04E9);   /* ld e,a */
    case 0x04E9: T(20); wr_word(0x1FC1, DE); GO(0x04ED);   /* ld ($1FC1),de */
    case 0x04ED: T(13); zp.a = rd(0x1F92); GO(0x04F0);   /* ld a,($1F92) */
    case 0x04F0: T(4); zp.a = sub8(zp.d); GO(0x04F1);   /* sub d */
    case 0x04F1: if (FLAG(FZ)) { T(12); GO(0x04F8); } T(7); GO(0x04F3);   /* jr z,$04F8 */
    case 0x04F3: T(4); GO(0x04F4);   /* nop */
    case 0x04F4: T(4); GO(0x04F5);   /* nop */
    case 0x04F5: T(10); GO(0x04FB);   /* jp $04FB */
    case 0x04F8: T(13); wr(0x1FC0, zp.a); GO(0x04FB);   /* ld ($1FC0),a */
    case 0x04FB: T(10); set_af(pop()); GO(0x04FC);   /* pop af */
    case 0x04FC: if (!FLAG(FC)) { T(12); GO(0x04B2); } T(7); GO(0x04FE);   /* jr nc,$04B2 */
    case 0x04FE: T(10); set_hl(pop()); GO(0x04FF);   /* pop hl */
    case 0x04FF: T(4); zp.d = zp.l; GO(0x0500);   /* ld d,l */
    case 0x0500: T(4); zp.d = inc8(zp.d); GO(0x0501);   /* inc d */
    case 0x0501: T(7); zp.l = rd(HL); GO(0x0502);   /* ld l,(hl) */
    case 0x0502: T(4); zp.h = dec8(zp.h); GO(0x0503);   /* dec h */
    case 0x0503: T(7); zp.a = add8(rd(HL)); GO(0x0504);   /* add a,(hl) */
    case 0x0504: T(4); zp.c = zp.a; GO(0x0505);   /* ld c,a */
    case 0x0505: T(15); zp.ix = add16(zp.ix, BC); GO(0x0507);   /* add ix,bc */
    case 0x0507: T(4); zp.h = dec8(zp.h); GO(0x0508);   /* dec h */
    case 0x0508: T(7); zp.a = add8(rd(HL)); GO(0x0509);   /* add a,(hl) */
    case 0x0509: T(4); zp.c = zp.a; GO(0x050A);   /* ld c,a */
    case 0x050A: T(15); zp.iy = add16(zp.iy, BC); GO(0x050C);   /* add iy,bc */
    case 0x050C: T(4); zp.e = zp.a; GO(0x050D);   /* ld e,a */
    case 0x050D: T(20); wr_word(0x1FC5, DE); GO(0x0511);   /* ld ($1FC5),de */
    case 0x0511: T(4); zp.a = zp.d; GO(0x0512);   /* ld a,d */
    case 0x0512: T(4); ex_af(); GO(0x0513);   /* ex af,af' */
    case 0x0513: T(4); exx(); GO(0x0514);   /* exx */
    case 0x0514: T(7); wr(HL, zp.d); GO(0x0515);   /* ld (hl),d */
    case 0x0515: T(19); zp.a = rd(zp.ix); GO(0x0518);   /* ld a,(ix+0) */
    case 0x0518: T(4); ex_de_hl(); GO(0x0519);   /* ex de,hl */
    case 0x0519: T(7); wr(HL, zp.e); GO(0x051A);   /* ld (hl),e */
    case 0x051A: T(4); ex_de_hl(); GO(0x051B);   /* ex de,hl */
    case 0x051B: T(7); wr(BC, zp.a); GO(0x051C);   /* ld (bc),a */
    case 0x051C: T(7); wr(HL, zp.e); GO(0x051D);   /* ld (hl),e */
    case 0x051D: T(4); exx(); GO(0x051E);   /* exx */
    case 0x051E: T(10); zp.sp = 0x1FB0; GO(0x0521);   /* ld sp,$1FB0 */
    case 0x0521: T(10); set_af(pop()); GO(0x0522);   /* pop af */
    case 0x0522: T(10); GO(!FLAG(FC) ? 0x061A : 0x0525);   /* jp nc,$061A */
    case 0x0525: T(10); set_de(pop()); GO(0x0526);   /* pop de */
    case 0x0526: T(4); ex_af(); GO(0x0527);   /* ex af,af' */
    case 0x0527: T(4); zp.a = sub8(zp.e); GO(0x0528);   /* sub e */
    case 0x0528: T(10); GO(!FLAG(FZ) ? 0x0537 : 0x052B);   /* jp nz,$0537 */
    case 0x052B: T(13); zp.a = rd(0x1FFF); GO(0x052E);   /* ld a,($1FFF) */
    case 0x052E: T(4); or8(zp.a); GO(0x052F);   /* or a */
    case 0x052F: T(10); GO(!FLAG(FZ) ? 0x052B : 0x0532);   /* jp nz,$052B */
    case 0x0532: T(7); zp.a = 0x00; GO(0x0534);   /* ld a,$00 */
    case 0x0534: T(10); GO(0x0543);   /* jp $0543 */
    case 0x0537: T(7); sub8(0xC0); GO(0x0539);   /* cp $C0 */
    case 0x0539: T(10); GO(FLAG(FC) ? 0x05D0 : 0x053C);   /* jp c,$05D0 */
    case 0x053C: T(13); zp.a = rd(0x1FFF); GO(0x053F);   /* ld a,($1FFF) */
    case 0x053F: T(4); or8(zp.a); GO(0x0540);   /* or a */
    case 0x0540: T(10); GO(!FLAG(FZ) ? 0x05D7 : 0x0543);   /* jp nz,$05D7 */
    case 0x0543: T(10); set_hl(0x6000); GO(0x0546);   /* ld hl,$6000 */
    case 0x0546: T(10); set_bc(pop()); GO(0x0547);   /* pop bc */
    case 0x0547: T(8); zp.b = rlc(zp.b); GO(0x0549);   /* rlc b */
    case 0x0549: T(7); wr(HL, zp.b); GO(0x054A);   /* ld (hl),b */
    case 0x054A: T(4); zp.a = zp.c; GO(0x054B);   /* ld a,c */
    case 0x054B: T(7); wr(HL, zp.a); GO(0x054C);   /* ld (hl),a */
    case 0x054C: T(4); rrca(); GO(0x054D);   /* rrca */
    case 0x054D: T(7); wr(HL, zp.a); GO(0x054E);   /* ld (hl),a */
    case 0x054E: T(4); rrca(); GO(0x054F);   /* rrca */
    case 0x054F: T(7); wr(HL, zp.a); GO(0x0550);   /* ld (hl),a */
    case 0x0550: T(4); rrca(); GO(0x0551);   /* rrca */
    case 0x0551: T(7); wr(HL, zp.a); GO(0x0552);   /* ld (hl),a */
    case 0x0552: T(4); rrca(); GO(0x0553);   /* rrca */
    case 0x0553: T(7); wr(HL, zp.a); GO(0x0554);   /* ld (hl),a */
    case 0x0554: T(4); rrca(); GO(0x0555);   /* rrca */
    case 0x0555: T(7); wr(HL, zp.a); GO(0x0556);   /* ld (hl),a */
    case 0x0556: T(4); rrca(); GO(0x0557);   /* rrca */
    case 0x0557: T(7); wr(HL, zp.a); GO(0x0558);   /* ld (hl),a */
    case 0x0558: T(4); rrca(); GO(0x0559);   /* rrca */
    case 0x0559: T(7); wr(HL, zp.a); GO(0x055A);   /* ld (hl),a */
    case 0x055A: T(10); set_hl(pop()); GO(0x055B);   /* pop hl */
    case 0x055B: T(10); set_bc(pop()); GO(0x055C);   /* pop bc */
    case 0x055C: T(16); ldi(); GO(0x055E);   /* ldi */
    case 0x055E: T(16); ldi(); GO(0x0560);   /* ldi */
    case 0x0560: T(16); ldi(); GO(0x0562);   /* ldi */
    case 0x0562: T(16); ldi(); GO(0x0564);   /* ldi */
    case 0x0564: T(10); GO(FLAG(FPV) ? 0x0574 : 0x0567);   /* jp pe,$0574 */
    case 0x0567: T(4); zp.a = zp.e; GO(0x0568);   /* ld a,e */
    case 0x0568: T(13); wr(0x1FB2, zp.a); GO(0x056B);   /* ld ($1FB2),a */
    case 0x056B: T(4); xor8(zp.a); GO(0x056C);   /* xor a */
    case 0x056C: T(13); wr(0x1FB0, zp.a); GO(0x056F);   /* ld ($1FB0),a */
    case 0x056F: T(7); zp.a = 0x00; GO(0x0571);   /* ld a,$00 */
    case 0x0571: T(4); GO(0x0572);   /* nop */
    case 0x0572: T(12); GO(0x057F);   /* jr $057F */
    case 0x0574: T(4); zp.a = zp.b; GO(0x0575);   /* ld a,b */
    case 0x0575: T(4); or8(zp.a); GO(0x0576);   /* or a */
    case 0x0576: T(10); GO(FLAG(FS) ? 0x05A3 : 0x0579);   /* jp m,$05A3 */
    case 0x0579: T(11); push(BC); GO(0x057A);   /* push bc */
    case 0x057A: T(11); push(HL); GO(0x057B);   /* push hl */
    case 0x057B: T(4); zp.a = zp.e; GO(0x057C);   /* ld a,e */
    case 0x057C: T(13); wr(0x1FB2, zp.a); GO(0x057F);   /* ld ($1FB2),a */
    case 0x057F: T(4); exx(); GO(0x0580);   /* exx */
    case 0x0580: T(7); wr(HL, zp.d); GO(0x0581);   /* ld (hl),d */
    case 0x0581: T(19); zp.a = rd(zp.iy); GO(0x0584);   /* ld a,(iy+0) */
    case 0x0584: T(4); ex_de_hl(); GO(0x0585);   /* ex de,hl */
    case 0x0585: T(7); wr(HL, zp.e); GO(0x0586);   /* ld (hl),e */
    case 0x0586: T(4); ex_de_hl(); GO(0x0587);   /* ex de,hl */
    case 0x0587: T(7); wr(BC, zp.a); GO(0x0588);   /* ld (bc),a */
    case 0x0588: T(7); wr(HL, zp.e); GO(0x0589);   /* ld (hl),e */
    case 0x0589: T(4); exx(); GO(0x058A);   /* exx */
    case 0x058A: T(13); zp.a = rd(0x1FFE); GO(0x058D);   /* ld a,($1FFE) */
    case 0x058D: T(4); or8(zp.a); GO(0x058E);   /* or a */
    case 0x058E: T(10); GO(FLAG(FZ) ? 0x028E : 0x0591);   /* jp z,$028E */
    case 0x0591: T(4); ex_af(); GO(0x0592);   /* ex af,af' */
    case 0x0592: T(4); xor8(zp.a); GO(0x0593);   /* xor a */
    case 0x0593: T(13); wr(0x1F86, zp.a); GO(0x0596);   /* ld ($1F86),a */
    case 0x0596: T(13); wr(0x1FA6, zp.a); GO(0x0599);   /* ld ($1FA6),a */
    case 0x0599: T(13); wr(0x1F87, zp.a); GO(0x059C);   /* ld ($1F87),a */
    case 0x059C: T(13); wr(0x1FA7, zp.a); GO(0x059F);   /* ld ($1FA7),a */
    case 0x059F: T(4); ex_af(); GO(0x05A0);   /* ex af,af' */
    case 0x05A0: T(10); GO(0x0064);   /* jp $0064 */
    case 0x05A3: T(4); zp.a = zp.e; GO(0x05A4);   /* ld a,e */
    case 0x05A4: T(4); zp.a = add8(zp.c); GO(0x05A5);   /* add a,c */
    case 0x05A5: T(13); wr(0x1FB2, zp.a); GO(0x05A8);   /* ld ($1FB2),a */
    case 0x05A8: T(4); xor8(zp.a); GO(0x05A9);   /* xor a */
    case 0x05A9: T(13); wr(0x1FB0, zp.a); GO(0x05AC);   /* ld ($1FB0),a */
    case 0x05AC: T(4); exx(); GO(0x05AD);   /* exx */
    case 0x05AD: T(7); wr(HL, zp.d); GO(0x05AE);   /* ld (hl),d */
    case 0x05AE: T(19); zp.a = rd(zp.iy); GO(0x05B1);   /* ld a,(iy+0) */
    case 0x05B1: T(4); ex_de_hl(); GO(0x05B2);   /* ex de,hl */
    case 0x05B2: T(7); wr(HL, zp.e); GO(0x05B3);   /* ld (hl),e */
    case 0x05B3: T(4); ex_de_hl(); GO(0x05B4);   /* ex de,hl */
    case 0x05B4: T(7); wr(BC, zp.a); GO(0x05B5);   /* ld (bc),a */
    case 0x05B5: T(7); wr(HL, zp.e); GO(0x05B6);   /* ld (hl),e */
    case 0x05B6: T(4); exx(); GO(0x05B7);   /* exx */
    case 0x05B7: T(13); zp.a = rd(0x1FFE); GO(0x05BA);   /* ld a,($1FFE) */
    case 0x05BA: T(4); or8(zp.a); GO(0x05BB);   /* or a */
    case 0x05BB: T(10); GO(FLAG(FZ) ? 0x028E : 0x05BE);   /* jp z,$028E */
    case 0x05BE: T(4); ex_af(); GO(0x05BF);   /* ex af,af' */
    case 0x05BF: T(4); xor8(zp.a); GO(0x05C0);   /* xor a */
    case 0x05C0: T(13); wr(0x1F86, zp.a); GO(0x05C3);   /* ld ($1F86),a */
    case 0x05C3: T(13); wr(0x1FA6, zp.a); GO(0x05C6);   /* ld ($1FA6),a */
    case 0x05C6: T(13); wr(0x1F87, zp.a); GO(0x05C9);   /* ld ($1F87),a */
    case 0x05C9: T(13); wr(0x1FA7, zp.a); GO(0x05CC);   /* ld ($1FA7),a */
    case 0x05CC: T(4); ex_af(); GO(0x05CD);   /* ex af,af' */
    case 0x05CD: T(10); GO(0x0064);   /* jp $0064 */
    case 0x05D0: T(7); zp.a = 0x01; GO(0x05D2);   /* ld a,$01 */
    case 0x05D2: T(13); wr(0x1FC4, zp.a); GO(0x05D5);   /* ld ($1FC4),a */
    case 0x05D5: T(7); zp.a = 0x00; GO(0x05D7);   /* ld a,$00 */
    case 0x05D7: T(13); zp.a = rd(0x1FA6); GO(0x05DA);   /* ld a,($1FA6) */
    case 0x05DA: T(4); or8(zp.a); GO(0x05DB);   /* or a */
    case 0x05DB: T(10); GO(FLAG(FS) ? 0x05E6 : 0x05DE);   /* jp m,$05E6 */
    case 0x05DE: T(4); GO(0x05DF);   /* nop */
    case 0x05DF: T(7); zp.a = 0x00; GO(0x05E1);   /* ld a,$00 */
    case 0x05E1: T(10); set_bc(0x0000); GO(0x05E4);   /* ld bc,$0000 */
    case 0x05E4: T(12); GO(0x05EE);   /* jr $05EE */
    case 0x05E6: T(7); zp.a = 0x40; GO(0x05E8);   /* ld a,$40 */
    case 0x05E8: T(13); wr(0x1FA6, zp.a); GO(0x05EB);   /* ld ($1FA6),a */
    case 0x05EB: T(13); wr(0x1FB0, zp.a); GO(0x05EE);   /* ld ($1FB0),a */
    case 0x05EE: T(4); GO(0x05EF);   /* nop */
    case 0x05EF: T(20); set_bc(word(0x0000)); GO(0x05F3);   /* ld bc,($0000) */
    case 0x05F3: T(20); set_bc(word(0x0000)); GO(0x05F7);   /* ld bc,($0000) */
    case 0x05F7: T(20); set_bc(word(0x0000)); GO(0x05FB);   /* ld bc,($0000) */
    case 0x05FB: T(20); set_bc(word(0x0000)); GO(0x05FF);   /* ld bc,($0000) */
    case 0x05FF: T(20); set_bc(word(0x0000)); GO(0x0603);   /* ld bc,($0000) */
    case 0x0603: T(20); set_bc(word(0x0000)); GO(0x0607);   /* ld bc,($0000) */
    case 0x0607: T(20); set_bc(word(0x0000)); GO(0x060B);   /* ld bc,($0000) */
    case 0x060B: T(20); set_bc(word(0x0000)); GO(0x060F);   /* ld bc,($0000) */
    case 0x060F: T(20); set_bc(word(0x0000)); GO(0x0613);   /* ld bc,($0000) */
    case 0x0613: T(20); set_bc(word(0x0000)); GO(0x0617);   /* ld bc,($0000) */
    case 0x0617: T(10); GO(0x057F);   /* jp $057F */
    case 0x061A: T(10); GO(FLAG(FZ) ? 0x0689 : 0x061D);   /* jp z,$0689 */
    case 0x061D: T(4); GO(0x061E);   /* nop */
    case 0x061E: T(4); GO(0x061F);   /* nop */
    case 0x061F: T(4); GO(0x0620);   /* nop */
    case 0x0620: T(10); set_bc(0x0000); GO(0x0623);   /* ld bc,$0000 */
    case 0x0623: T(20); set_bc(word(0x0000)); GO(0x0627);   /* ld bc,($0000) */
    case 0x0627: T(20); set_bc(word(0x0000)); GO(0x062B);   /* ld bc,($0000) */
    case 0x062B: T(13); zp.a = rd(0x1FA6); GO(0x062E);   /* ld a,($1FA6) */
    case 0x062E: T(4); or8(zp.a); GO(0x062F);   /* or a */
    case 0x062F: T(10); GO(FLAG(FS) ? 0x05E6 : 0x0632);   /* jp m,$05E6 */
    case 0x0632: T(10); GO(!FLAG(FZ) ? 0x0646 : 0x0635);   /* jp nz,$0646 */
    case 0x0635: T(4); GO(0x0636);   /* nop */
    case 0x0636: T(7); zp.a = 0x00; GO(0x0638);   /* ld a,$00 */
    case 0x0638: T(10); set_bc(0x0000); GO(0x063B);   /* ld bc,$0000 */
    case 0x063B: T(20); set_bc(word(0x0000)); GO(0x063F);   /* ld bc,($0000) */
    case 0x063F: T(20); set_bc(word(0x0000)); GO(0x0643);   /* ld bc,($0000) */
    case 0x0643: T(10); GO(0x0663);   /* jp $0663 */
    case 0x0646: T(10); set_de(pop()); GO(0x0647);   /* pop de */
    case 0x0647: T(4); ex_af(); GO(0x0648);   /* ex af,af' */
    case 0x0648: T(4); sub8(zp.e); GO(0x0649);   /* cp e */
    case 0x0649: T(10); GO(FLAG(FZ) ? 0x0659 : 0x064C);   /* jp z,$0659 */
    case 0x064C: T(7); zp.a = 0x00; GO(0x064E);   /* ld a,$00 */
    case 0x064E: T(20); set_bc(word(0x0000)); GO(0x0652);   /* ld bc,($0000) */
    case 0x0652: T(20); set_bc(word(0x0000)); GO(0x0656);   /* ld bc,($0000) */
    case 0x0656: T(10); GO(0x066A);   /* jp $066A */
    case 0x0659: T(4); xor8(zp.a); GO(0x065A);   /* xor a */
    case 0x065A: T(13); wr(0x1FC4, zp.a); GO(0x065D);   /* ld ($1FC4),a */
    case 0x065D: T(13); wr(0x1FA6, zp.a); GO(0x0660);   /* ld ($1FA6),a */
    case 0x0660: T(13); wr(0x1FA7, zp.a); GO(0x0663);   /* ld ($1FA7),a */
    case 0x0663: T(13); zp.a = rd(0x1F86); GO(0x0666);   /* ld a,($1F86) */
    case 0x0666: T(4); or8(zp.a); GO(0x0667);   /* or a */
    case 0x0667: T(10); GO(FLAG(FZ) ? 0x06CE : 0x066A);   /* jp z,$06CE */
    case 0x066A: T(4); GO(0x066B);   /* nop */
    case 0x066B: T(4); GO(0x066C);   /* nop */
    case 0x066C: T(4); GO(0x066D);   /* nop */
    case 0x066D: T(7); zp.a = 0x00; GO(0x066F);   /* ld a,$00 */
    case 0x066F: T(10); set_bc(0x0000); GO(0x0672);   /* ld bc,$0000 */
    case 0x0672: T(20); set_bc(word(0x0000)); GO(0x0676);   /* ld bc,($0000) */
    case 0x0676: T(20); set_bc(word(0x0000)); GO(0x067A);   /* ld bc,($0000) */
    case 0x067A: T(20); set_bc(word(0x0000)); GO(0x067E);   /* ld bc,($0000) */
    case 0x067E: T(20); set_bc(word(0x0000)); GO(0x0682);   /* ld bc,($0000) */
    case 0x0682: T(20); set_bc(word(0x0000)); GO(0x0686);   /* ld bc,($0000) */
    case 0x0686: T(10); GO(0x057F);   /* jp $057F */
    case 0x0689: T(4); xor8(zp.a); GO(0x068A);   /* xor a */
    case 0x068A: T(13); wr(0x1FC4, zp.a); GO(0x068D);   /* ld ($1FC4),a */
    case 0x068D: T(13); wr(0x1FC6, zp.a); GO(0x0690);   /* ld ($1FC6),a */
    case 0x0690: T(13); wr(0x1FB2, zp.a); GO(0x0693);   /* ld ($1FB2),a */
    case 0x0693: T(7); zp.a = 0x80; GO(0x0695);   /* ld a,$80 */
    case 0x0695: T(13); wr(0x1FC5, zp.a); GO(0x0698);   /* ld ($1FC5),a */
    case 0x0698: T(7); zp.a = 0x01; GO(0x069A);   /* ld a,$01 */
    case 0x069A: T(13); wr(0x1FB0, zp.a); GO(0x069D);   /* ld ($1FB0),a */
    case 0x069D: T(13); wr(0x1F2A, zp.a); GO(0x06A0);   /* ld ($1F2A),a */
    case 0x06A0: T(13); zp.a = rd(0x1FFB); GO(0x06A3);   /* ld a,($1FFB) */
    case 0x06A3: T(13); wr(0x1FFC, zp.a); GO(0x06A6);   /* ld ($1FFC),a */
    case 0x06A6: T(10); zp.sp = 0x1FA0; GO(0x06A9);   /* ld sp,$1FA0 */
    case 0x06A9: T(10); set_hl(pop()); GO(0x06AA);   /* pop hl */
    case 0x06AA: T(10); set_de(pop()); GO(0x06AB);   /* pop de */
    case 0x06AB: T(10); set_bc(pop()); GO(0x06AC);   /* pop bc */
    case 0x06AC: T(10); zp.sp = 0x1FBA; GO(0x06AF);   /* ld sp,$1FBA */
    case 0x06AF: T(11); push(BC); GO(0x06B0);   /* push bc */
    case 0x06B0: T(11); push(DE); GO(0x06B1);   /* push de */
    case 0x06B1: T(11); push(HL); GO(0x06B2);   /* push hl */
    case 0x06B2: T(4); xor8(zp.a); GO(0x06B3);   /* xor a */
    case 0x06B3: T(13); wr(0x1F2A, zp.a); GO(0x06B6);   /* ld ($1F2A),a */
    case 0x06B6: T(4); GO(0x06B7);   /* nop */
    case 0x06B7: T(20); set_bc(word(0x0000)); GO(0x06BB);   /* ld bc,($0000) */
    case 0x06BB: T(20); set_bc(word(0x0000)); GO(0x06BF);   /* ld bc,($0000) */
    case 0x06BF: T(20); set_bc(word(0x0000)); GO(0x06C3);   /* ld bc,($0000) */
    case 0x06C3: T(20); set_bc(word(0x0000)); GO(0x06C7);   /* ld bc,($0000) */
    case 0x06C7: T(20); set_bc(word(0x0000)); GO(0x06CB);   /* ld bc,($0000) */
    case 0x06CB: T(10); GO(0x057F);   /* jp $057F */

    /* the end, FM 6's pan from $1FF8, the DAC off, $1FFC and $1FFD cleared, back to idle */
    case 0x06CE: T(7); zp.a = 0x80; GO(0x06D0);   /* ld a,$80 */
    case 0x06D0: T(13); wr(0x1F2A, zp.a); GO(0x06D3);   /* ld ($1F2A),a */
    case 0x06D3: T(20); zp.ix = word(0x0000); GO(0x06D7);   /* ld ix,($0000) */
    case 0x06D7: T(20); zp.ix = word(0x0000); GO(0x06DB);   /* ld ix,($0000) */
    case 0x06DB: T(10); set_hl(0x4002); GO(0x06DE);   /* ld hl,$4002 */
    case 0x06DE: T(10); wr(HL, 0xB6); GO(0x06E0);   /* ld (hl),$B6 */
    case 0x06E0: T(6); set_hl((uint16_t)(HL + 1)); GO(0x06E1);   /* inc hl */
    case 0x06E1: T(13); zp.a = rd(0x1FF8); GO(0x06E4);   /* ld a,($1FF8) */
    case 0x06E4: T(7); wr(HL, zp.a); GO(0x06E5);   /* ld (hl),a */
    case 0x06E5: T(20); zp.ix = word(0x0000); GO(0x06E9);   /* ld ix,($0000) */
    case 0x06E9: T(20); zp.ix = word(0x0000); GO(0x06ED);   /* ld ix,($0000) */
    case 0x06ED: T(10); set_hl(0x4000); GO(0x06F0);   /* ld hl,$4000 */
    case 0x06F0: T(10); wr(HL, 0x2B); GO(0x06F2);   /* ld (hl),$2B */
    case 0x06F2: T(6); set_hl((uint16_t)(HL + 1)); GO(0x06F3);   /* inc hl */
    case 0x06F3: T(4); xor8(zp.a); GO(0x06F4);   /* xor a */
    case 0x06F4: T(7); wr(HL, zp.a); GO(0x06F5);   /* ld (hl),a */
    case 0x06F5: T(13); wr(0x1FFC, zp.a); GO(0x06F8);   /* ld ($1FFC),a */
    case 0x06F8: T(13); wr(0x1FFD, zp.a); GO(0x06FB);   /* ld ($1FFD),a */
    case 0x06FB: T(13); wr(0x1F2A, zp.a); GO(0x06FE);   /* ld ($1F2A),a */
    case 0x06FE: T(10); GO(0x005D);   /* jp $005D */
    default: T(4); GO(0x0000);                      /* (no other address runs) */
    }
}

/* whether the RAM holds the program (SoundInit loads it under reset) */
static int program_loaded(void)
{
    for (uint32_t i = 0; i < PROGRAM_SIZE; i++)
        if (z80_mem[i] != rom8(PROGRAM + i)) return 0;
    return 1;
}

/* run the Z80 until it has caught up with the client's time. Out of a reset with the RAM not
 * the program (all zero before SoundInit, the oracle's Z80 runs NOPs to $6000, whose $FF is RST
 * $38, and so on round, writing only through the bank window) it writes nothing till the next. */
static void catch_up(void)
{
    if (zp.running == 1) zp.running = program_loaded() ? 2 : 3;
    if (zp.running == 3) return;
    while (zp.running && !zp.bus_taken && !zp.dma_wait && zp.zc < zp.now)
        instruction();
}

void z80_player_run(uint32_t mclk)
{
    if (z80_player_native) { z80_native_run(mclk); return; }
    zp.now += mclk;
    catch_up();
}


void z80_player_reset(uint16_t v)
{
    if (z80_player_native) { z80_native_reset(v); return; }
    if (v & 0x100) {
        if (zp.running) return;
        zp.running = 1;
        zp.pc = 0;                                  /* (the registers are kept) */
        zp.ym_free = 0;
        if (!zp.bus_taken) restart();
        return;
    }
    zp.running = 0;
}

void z80_player_busreq(uint16_t v)
{
    if (z80_player_native) { z80_native_busreq(v); return; }
    if (v & 0x100) {
        zp.bus_taken = 1;
        return;
    }
    if (zp.bus_taken && zp.running) restart();
    zp.bus_taken = 0;
}

void z80_player_frame(void) { zp.frame = zp.now; }

void z80_player_power_on(void)
{
    memset(z80_mem, 0, sizeof z80_mem);
    memset(&zp, 0, sizeof zp);
    zp.f = FZ;                                      /* (as the oracle's Z80 starts) */
}
