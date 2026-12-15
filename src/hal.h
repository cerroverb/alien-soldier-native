/* The hardware the game touches. One function per 68k access of the width it names, in the
 * order the 68k makes them, the tests check every write against the capture's, in order and
 * width (test/hal_replay.c), the native build maps them onto pulseman (native/hal_native.c). */
#pragma once
#include <stdint.h>

#define VDP_DATA_PORT 0xC00000u
#define VDP_CTRL_PORT 0xC00004u
#define PSG_PORT      0xC00011u
#define Z80_RAM_BASE  0xA00000u      /* Z80 RAM, $A04000-$A04003 is the YM2612 */
#define YM_BASE       0xA04000u
#define IO_VERSION    0xA10001u
#define PAD1_DATA     0xA10003u
#define PAD2_DATA     0xA10005u
#define PAD1_CTRL     0xA10009u
#define PAD2_CTRL     0xA1000Bu
#define Z80_BUSREQ    0xA11100u
#define Z80_RESET     0xA11200u
#define TMSS_REG      0xA14000u

/* VDP */
uint16_t vdp_status(void);           /* move.w (VDP_CTRL).l, the status word */
uint16_t vdp_read(void);             /* move.w (VDP_DATA).l */
void vdp_ctrl(uint32_t v);           /* move.l to the control port (a command, or two register writes) */
void vdp_ctrl16(uint16_t v);         /* move.w to the control port */
void vdp_data(uint16_t v);           /* move.w to the data port */
void vdp_data32(uint32_t v);         /* move.l to the data port */

/* sound */
void psg_write(uint8_t v);           /* move.b to $C00011 */
uint8_t ym_read8(uint16_t off);      /* move.b from $A04000 + off (the busy flag), the Z80's bus held */
void ym_write8(uint16_t off, uint8_t v);       /* move.b to $A04000 + off */
uint8_t z80_ram_read8(uint16_t off);           /* move.b from Z80 RAM, the bus held */
void z80_ram_write8(uint16_t off, uint8_t v);  /* move.b to Z80 RAM */
void z80_ram_write32(uint16_t off, uint32_t v); /* move.l to Z80 RAM (the boot's clear) */
void z80_busreq(uint16_t v);         /* move.w to $A11100, $100 takes the Z80's bus, 0 gives it back */
uint8_t z80_busack(void);            /* btst #0,($A11100).l reads this byte, bit 0 set while the Z80 has it */
void z80_reset(uint16_t v);          /* move.w to $A11200, 0 holds the Z80 (and the YM2612) in reset */
uint8_t z80_busreq_bset(void);       /* bset #0,($A11100).l, asks for the bus, returns bit 0 as read
                                        (1, the Z80 still has it) */
uint8_t z80_busreq_bclr(void);       /* bclr #0,($A11100).l, gives it back, returns bit 0 as read */

/* the I/O chip */
uint8_t io_read8(uint32_t addr);     /* move.b from $A10001-$A1001F (version, pad data and control) */
void io_write8(uint32_t addr, uint8_t v);
uint16_t io_read16(uint32_t addr);   /* tst.w at boot */
uint32_t io_read32(uint32_t addr);   /* tst.l at boot */
void tmss_write(uint32_t v);         /* move.l 'SEGA' to $A14000 */

/* the 68k's status register, its interrupt mask (move #x,sr / move sr,-(sp) / move (sp)+,sr) */
uint16_t cpu_get_sr(void);
void cpu_set_sr(uint16_t sr);

/* a wait for the vertical blank, the 68k spun on something the interrupt changes */
void hal_wait_vblank(void);
/* MainLoop's (the job list run, nothing under way), natively, where a save state is taken and
 * where the game goes on from after one is loaded */
void hal_wait_vblank_main(void);

/* a busy loop that only takes time, `loops` turns of a dbf (about 10 cycles each). With the
 * interrupts masked, the vertical blanks it spans are lost but one (stage 5's ~21 frames) */
void cpu_spin(uint32_t loops);
void cpu_nops(uint32_t n);                 /* a run of n nops (4 cycles each), the H-interrupt handlers' waits */
void cpu_charge(uint32_t cycles);          /* a routine's 68k cycles onto the clock (the native game, native/cycles.c) */
void cpu_charge_mclk(uint32_t mclk);       /* the same in master clocks (7 a cycle), the remainder kept */
void cpu_charge_fit(uint32_t cycles);      /* a cost measured on BlastEm (its refresh in it), as instruction time without the refresh's share */
void cpu_charge_insn(uint32_t cycles);     /* cycles counted from the instructions' times, the bus refresh's 2 every 128 added at the syncs */
extern uint32_t cpu_charge_owner;          /* the routine (its 68k address) the charges belong to, for the trace */
void cpu_mark(uint32_t pc);                /* a timing mark, the 68k reaching pc now (the native game logs it with ALIENSOLDIER_MARKS) */

/* the 68000's time of divu.w as the oracle's core counts it (m68kops.h UseDivuCycles, the
 * quotient within 16 bits), 76 and, a quotient bit at a time, 0, 2 or 4 more, the ea's time
 * (m68ki_cycles, 0 for Dn, 4 for #imm) is the caller's. On overflow the core takes 10. */
static inline uint32_t divu_cycles(uint32_t dst, uint16_t divisor)
{
    if (!divisor) return 0;
    if (dst / divisor > 0xFFFF) return 10;
    uint32_t c = 76, src = (uint32_t)divisor << 16;
    for (int i = 0; i < 15; i++) {
        if ((int32_t)dst < 0) { dst <<= 1; dst -= src; }
        else { dst <<= 1; c += 4; if (dst >= src) { dst -= src; c -= 2; } }
    }
    return c;
}

/* the 68000's time of muls.w <Dn>,Dn (the oracle's UseMulsCycles, BlastEm's muls_cycles), 38 and
 * 2 for each 01 or 10 in the source's bits (with a 0 below them) */
static inline uint32_t muls_cycles(uint16_t src)
{
    uint32_t c = 38;
    for (uint16_t t = (uint16_t)((src << 1) ^ src); t; t >>= 1) if (t & 1) c += 2;
    return c;
}

/* the 68000's time of divs.w <ea>,Dn (GPGX's getDivs68kCycles, as the oracle counts it), the
 * ea's time included, on rush0 the oracle gave 152 and 154 for WeaponRanger's divs.w #$7D
 * (quotients 1 and 0) */
static inline uint32_t divs_cycles(int32_t dividend, int16_t divisor, uint32_t ea)
{
    if (!divisor) return ea;
    uint32_t m = 6;
    if (dividend < 0) m++;
    uint32_t ad = (uint32_t)(dividend < 0 ? -dividend : dividend), av = (uint32_t)(divisor < 0 ? -divisor : divisor);
    if ((ad >> 16) >= av) return (m + 2) * 2 + ea;      /* overflow */
    m += 55;
    if (divisor >= 0) m += dividend >= 0 ? -1 : 1;
    uint32_t q = ad / av;
    for (int i = 0; i < 15; i++) { if (!(q & 0x8000)) m++; q <<= 1; }
    return m * 2 + ea;
}
void cpu_charge_hint(uint32_t cycles);    /* an H-interrupt's handler ran (its instructions' cycles), its time and the exception's taken from the 68k's work */
void cpu_vdp_wait(uint32_t words);         /* the 68k held for words written to the data port while the display runs (the VDP's slots) */
