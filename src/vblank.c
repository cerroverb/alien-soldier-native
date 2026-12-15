/* The vertical-blank interrupt and what it runs every frame. Treasure's engine, as in Gunstar
 * Heroes (gunstars' src/vblank.c), with Alien Soldier's own, the Z80 told while the 68k's DMAs
 * run (a flag in its RAM), a sound countdown, and a frame divider that slows the game. */
#include "game.h"

#define MODE_TABLE 0x000C7Cu     /* dc.l, each mode's routine, by v_mode */
#define Z80_DMA_FLAG 0x1FFF      /* Z80 RAM, 1 while the 68k's vertical blank runs its DMAs */

/* the flag in Z80 RAM, written with the Z80 off its bus */
/* the 68k's write to the Z80's RAM ($A01FFF, the DMA flag) as the oracle times it, 56 cycles
 * for move.b #,abs.l (20 on the 68k's own bus), the bus requests before it spin once (bset 24,
 * bne.s 10) in every frame timed (out/cycles/vbtime.py) */
#define Z80_RAM_WRITE 56
#define BUS_SPIN      (24 + 10)

static void z80_dma_flag(uint8_t v)
{
    /* charged around the accesses, each at its instruction's start as the oracle's core makes
     * them, the request at the first bset's, the write at move.b's, the release at bclr's (the
     * Z80 is held between, the oracle's Z80 stops ~675 master clocks) */
    while (z80_busreq_bset()) {}
    cpu_charge_insn(BUS_SPIN + 24 + 8);
    z80_ram_write8(Z80_DMA_FLAG, v);
    cpu_charge_insn(21);
    while (!z80_busreq_bclr()) {}
    cpu_charge_insn(Z80_RAM_WRITE - 21 + 24 + 8);
}

/* $000A7A. The vertical blank, where the game runs. With the last frame's logic finished
 * (v_frameReady), a whole frame, the pads, the DMAs, the VDP's registers, the sound, the pause,
 * the random number, the game, the interrupt mask lowered to 3 meanwhile, so a vertical blank
 * can come during the game's logic. When that happens (the logic still running), or when the
 * frame divider skips this one, only the H-interrupt effect, register 0 and the sound, a frame
 * the game lags. On a PAL console (v_consoleVersion bit 6) the 68k waits a while first. */

void VBlank(void)
{
    cpu_mark(0xA7A);
    /* charged by instruction (the 68000's times, movem.l of 14 registers 120 and 124, the calls'
     * jsr 20 and bsr.w 18, the callees' time theirs), the median was 982 (the full path), the
     * short path about 790 */
    uint32_t d2 = reg_d2;                /* the interrupt keeps the registers (movem) */
    cpu_charge_insn(16);                                  /* move.w #$2700,sr, the flag's write its own (z80_dma_flag) */
    uint32_t c = 120 + 16 + 8 + 8 + 16;
    cpu_set_sr(0x2700);
    z80_dma_flag(1);
    while (!(vdp_status() & 8)) {}
    if (rd8(v_consoleVersion) & 0x40) { c += 12 + 8 + 0x300 * 10 + 14; cpu_spin(0x300); } else c += 10;   /* (the wait, never ran, from the listing) */
    cpu_charge_insn(c + 20);                              /* (paid before the calls, as the cartridge runs) */
    HintEffect();
    cpu_charge_insn(18);
    VdpWriteReg0();
    uint8_t count = rd8(v_soundCountdown);
    c = 12;
    if (count) {
        c += 8 + 16;
        wr8(v_soundCountdown, (uint8_t)(count - 1));
        if (count == 1) { c += 8 + 16; wr8(v_soundQueue + 3, 1); } else c += 10;
    } else c += 10;
    int16_t divider = (int16_t)(rd16(v_frameDivider) - 1);
    wr16(v_frameDivider, (uint16_t)divider);
    c += 16;
    if (divider < 0) { c += 8 + 8 + 12 + 12; wr16(v_frameDivider, (uint16_t)(4 - rd16(v_slowdown))); } else c += 10;
    int run = rd8(v_frameReady) != 0;
    c += 12;
    if (run) {
        c += 10 + 12;
        if (rd16(v_slowdown)) {
            c += 8 + 12;                                  /* (the slowdown's frames, never ran, from the listing) */
            if (!(rd8(0x813E) & 0x80)) {
                c += 8 + 16;
                if (rd16(v_frameDivider) == 1) { run = 0; c += 10; } else c += 8;
            } else c += 10;
        } else c += 10;
    } else c += 8;
    if (!run) {
        cpu_charge_insn(c);
        z80_dma_flag(0);
        cpu_set_sr(0x2300);
        cpu_charge_insn(16 + 18);
        UpdateSound();
        cpu_charge_insn(124 + 20);
        reg_d2 = d2;
        return;
    }
    c += 16 + 18;
    wr8(v_frameReady, 0);
    cpu_charge_insn(c);
    cpu_mark(0xB32);
    ReadPads();
    cpu_charge_insn(18);
    cpu_mark(0xB36);
    VBlankDma();
    cpu_charge_insn(18);
    cpu_mark(0xB3A);
    VdpWriteRegs();
    cpu_charge_insn(20);
    cpu_mark(0xB3E);
    ScrollLayout();
    cpu_mark(0xB44);
    z80_dma_flag(0);
    cpu_set_sr(0x2300);
    cpu_charge_insn(16 + 18);
    cpu_mark(0xB64);
    UpdateSound();
    cpu_charge_insn(18);
    cpu_mark(0xB68);
    CheckPause();
    cpu_charge_insn(20);
    cpu_mark(0xB6C);
    Random();
    cpu_charge_insn(18);
    cpu_mark(0xB72);
    cpu_mark(0xC16);
    GameFrame();
    cpu_mark(0xB76);
    wr8(v_frameReady, 1);
    cpu_charge_insn(16 + 124 + 20);
    reg_d2 = d2;
}

/* $000B82. Start pressed on a pad that may pause, while pausing is allowed, pauses the game, or
 * resumes it, and asks the sound driver to do the same. */
void CheckPause(void)
{
    /* charged by instruction (the 68000's times), the median was 124 */
    uint8_t flags = rd8(v_pauseFlags);
    if (!(flags & 0x40)) { cpu_charge_insn(12 + 10 + 10 + 16); return; }
    uint32_t c = 12 + 10 + 12 + 4 + 10;
    uint8_t pressed = 0;
    if (flags & 0x01) { pressed |= rd8(v_padPressed); c += 12 + 12; } else c += 10;
    c += 10;
    if (flags & 0x02) { pressed |= rd8(v_padPressed + 1); c += 12 + 12; } else c += 10;
    c += 4;
    if (!(pressed & 0x80)) { cpu_charge_insn(c + 10 + 16); return; }
    c += 12 + 4;
    if (!(flags & 0x80)) {
        cpu_charge_insn(c + 12 + 12 + 12 + 16 + 16);
        wr8(v_pauseFlags, flags | 0x80);
        wr8(v_soundPause, 0x01);
    } else {
        cpu_charge_insn(c + 10 + 14 + 12 + 16 + 16);
        wr8(v_pauseFlags, flags & 0x7F);
        wr8(v_soundPause, 0x80);
    }
}

/* $000C16. The game's frame, the timers, then the routine the mode table names for v_mode. */
void GameFrame(void)
{
    /* charged by instruction (the 68000's times), all of it before the mode's routine, which it
     * jumps to (the median, 108, was charged at the return, after the mode's whole frame) */
    if (rd16(v_modeTimer)) { cpu_charge_insn(12 + 8 + 16); wr16(v_modeTimer, (uint16_t)(rd16(v_modeTimer) - 1)); }
    else cpu_charge_insn(12 + 10);
    wr16(v_vblankCount, (uint16_t)(rd16(v_vblankCount) + 1));
    cpu_charge_insn(16 + 10 + 20);
    DemoFrame();
    cpu_charge_insn(12 + 18 + 8);
    call68k(rom32(MODE_TABLE + rd16(v_mode)));
}
