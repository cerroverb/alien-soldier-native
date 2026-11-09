/* The vertical-blank interrupt and what it runs every frame. Treasure's engine, as in Gunstar
 * Heroes (gunstars' src/vblank.c), with Alien Soldier's own, the Z80 told while the 68k's DMAs
 * run (a flag in its RAM), a sound countdown, and a frame divider that slows the game. */
#include "game.h"

#define MODE_TABLE 0x000C7Cu     /* dc.l, each mode's routine, by v_mode */
#define Z80_DMA_FLAG 0x1FFF      /* Z80 RAM, 1 while the 68k's vertical blank runs its DMAs */

/* the flag in Z80 RAM, written with the Z80 off its bus */
static void z80_dma_flag(uint8_t v)
{
    while (z80_busreq_bset()) {}
    z80_ram_write8(Z80_DMA_FLAG, v);
    while (!z80_busreq_bclr()) {}
}

/* $000A7A. The vertical blank, where the game runs. With the last frame's logic finished
 * (v_frameReady), a whole frame, the pads, the DMAs, the VDP's registers, the sound, the pause,
 * the random number, the game, the interrupt mask lowered to 3 meanwhile, so a vertical blank
 * can come during the game's logic. When that happens (the logic still running), or when the
 * frame divider skips this one, only the H-interrupt effect, register 0 and the sound, a frame
 * the game lags. On a PAL console (v_consoleVersion bit 6) the 68k waits a while first. */
void VBlank(void)
{
    uint32_t d2 = reg_d2;                /* the interrupt keeps the registers (movem) */
    cpu_set_sr(0x2700);
    z80_dma_flag(1);
    while (!(vdp_status() & 8)) {}
    if (rd8(v_consoleVersion) & 0x40) cpu_spin(0x300);
    HintEffect();
    VdpWriteReg0();
    uint8_t count = rd8(v_soundCountdown);
    if (count) {
        wr8(v_soundCountdown, (uint8_t)(count - 1));
        if (count == 1) wr8(v_soundQueue + 3, 1);
    }
    int16_t divider = (int16_t)(rd16(v_frameDivider) - 1);
    wr16(v_frameDivider, (uint16_t)divider);
    if (divider < 0) wr16(v_frameDivider, (uint16_t)(4 - rd16(v_slowdown)));
    int run = rd8(v_frameReady) != 0;
    if (run && rd16(v_slowdown) && !(rd8(0x813E) & 0x80) && rd16(v_frameDivider) == 1) run = 0;
    if (!run) {
        z80_dma_flag(0);
        cpu_set_sr(0x2300);
        UpdateSound();
        reg_d2 = d2;
        return;
    }
    wr8(v_frameReady, 0);
    ReadPads();
    VBlankDma();
    VdpWriteRegs();
    ScrollLayout();
    z80_dma_flag(0);
    cpu_set_sr(0x2300);
    UpdateSound();
    CheckPause();
    Random();
    GameFrame();
    wr8(v_frameReady, 1);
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
    if (rd16(v_modeTimer)) wr16(v_modeTimer, (uint16_t)(rd16(v_modeTimer) - 1));
    wr16(v_vblankCount, (uint16_t)(rd16(v_vblankCount) + 1));
    DemoFrame();
    call68k(rom32(MODE_TABLE + rd16(v_mode)));
}
