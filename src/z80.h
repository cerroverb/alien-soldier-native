/* The Z80's sample player ported to C (z80.c). */
#pragma once
#include <stdint.h>

struct Z80Player {
    /* time, in master clocks (15 a Z80 cycle) since the player's clock started */
    uint64_t now;           /* the client's time, how far z80_player_run has been told */
    uint64_t zc;            /* the Z80's, the time of its current memory access, or the end of
                               the instruction it last ran */
    uint64_t frame;         /* the start of the frame (the YM2612 busy flag's 42-clock grid) */
    uint64_t ym_free;       /* the end of the YM2612's busy flag */
    uint8_t running;        /* out of reset, 1 just out, 2 running the program, 3 not the program */
    uint8_t bus_taken;      /* the 68k holds the bus, the Z80 waits */
    uint16_t pc, sp, ix, iy;
    uint8_t a, f, b, c, d, e, h, l;
    uint8_t a2, f2;                     /* AF' (EX AF,AF') */
    uint8_t b2, c2, d2, e2, h2, l2;     /* the other set (EXX) */
    uint32_t bank;          /* the bank window's 68k address (bits 15-23) */
    uint64_t dma_end;       /* the VDP's DMA from the 68k's bus, its end (0, none) */
    uint8_t dma_more;       /* it goes on past dma_end (in the active display, a line at a time) */
    uint8_t dma_wait;       /* the Z80 waited for it with more to come, it waits for the end of
                               each part z80_player_dma tells, until the last */
    /* the native player's (z80_native.c), its resume point, the cycles from the last access to the
     * next one's start, and their instructions' lengths (a DJNZ wait 0 and its turns), where a hold
     * stopped it, what it keeps between accesses */
    uint16_t n_at;
    uint32_t n_gap;
    uint8_t n_len[96], n_nlen;
    uint64_t n_hold;
    uint8_t n_i, n_v, n_req, n_pos, n_page, n_byte, n_half;
};
extern uint8_t z80_mem[0x2000];
extern struct Z80Player zp;

/* the platform's YM2612, a port write (0 / 1 part I's address / data, 2 / 3 part II's) at zp.zc */
extern void (*z80_player_ym)(int port, uint8_t value);

void z80_player_run(uint32_t mclk);         /* time went by (master clocks) */
void z80_player_reset(uint16_t v);          /* the 68k wrote $A11200, $100 runs the program from 0 */
void z80_player_busreq(uint16_t v);         /* the 68k wrote $A11100, $100 takes the bus */
extern uint32_t z80_player_bank_accesses;   /* the Z80's accesses to the 68k's bus, counted (the HAL takes and clears them) */
void z80_player_frame(void);                /* a frame starts (now) */
void z80_player_ym_busy(uint64_t t);        /* a data write to the YM2612 at t (the 68k's too) */
void z80_player_dma(uint64_t end, int more);    /* the VDP's DMA from the 68k's bus, as it stands */
void z80_player_power_on(void);

/* --slowdown off, z80_native.c runs the program without its instructions (set before power on,
 * the trace callback is not called) */
extern int z80_player_native;
void z80_native_run(uint32_t mclk);
void z80_native_reset(uint16_t v);
void z80_native_busreq(uint16_t v);
void z80_native_dma(uint64_t end, int more);

/* a native tool's trace of the player, each instruction's start (master clocks) and pc */
typedef void (*Z80TraceFn)(uint64_t t, uint16_t pc);
extern Z80TraceFn z80_player_trace;
