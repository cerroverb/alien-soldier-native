/* The weapon setup screen before a game (modes $70 and $74), the player stands in a room with
 * the weapons, the screen's states by $FFA29C (the words at $1F140, from $1F14E). Alien
 * Soldier's own code. */
#include "game.h"

#define SETUP_STATE 0xA29Cu              /* word, the screen's state, an index times 2 */

/* (the code at $011256, in sub_1127E's routine) The font's tiles ($0ED7A4) to VRAM $2000 by a
 * DMA made at once, the Z80's bus held, with the interrupts masked, the DMA's words built under
 * the queue's head, then written to the VDP. */
static void FontDma(void)
{
    uint16_t q = rd16(v_dmaQueue);
    q -= 2; wr16(q, 0x80);
    q -= 2; wr16(q, 0x6000);
    uint32_t src = 0x0ED7A4 >> 1;
    wr32(0x8040, src);
    uint8_t mid = rd8(0x8042), high = rd8(0x8041) & 0x7F;
    q -= 1; wr8(q, (uint8_t)src);
    q -= 1; wr8(q, 0x95);
    q -= 1; wr8(q, mid);
    q -= 1; wr8(q, 0x96);
    q -= 1; wr8(q, high);
    q -= 1; wr8(q, 0x97);
    q -= 2; wr16(q, 0x8F02);
    q -= 4; wr32(q, 0x94209000);
    uint16_t sr = cpu_get_sr();
    cpu_set_sr(0x2700);
    while (z80_busreq_bset()) {}
    vdp_ctrl16((uint16_t)(rd16((uint16_t)(v_vdpRegs + 2)) | 0x10));
    vdp_ctrl(rd32(q)); q += 4;
    vdp_ctrl(rd32(q)); q += 4;
    vdp_ctrl(rd32(q)); q += 4;
    vdp_ctrl16(rd16(q)); q += 2;
    vdp_ctrl16(rd16(q));
    vdp_ctrl16((uint16_t)(rd16((uint16_t)(v_vdpRegs + 2)) & ~0x10));
    while (!z80_busreq_bclr()) {}
    cpu_set_sr(sr);
}

/* $01F002. The setup's buffers at $FF0D00, $FF0D80, $FF0E00 filled with $FF, $82 at $FF78FF. */
void ClearSetupBuffers(void)
{
    for (uint16_t i = 0; i < 0x80; i += 2) {
        wr16((uint16_t)(0x0D00 + i), 0xFF);
        wr16((uint16_t)(0x0D80 + i), 0xFF);
        wr16((uint16_t)(0x0E00 + i), 0xFF);
    }
    wr8(0x78FF, 0x82);
}

/* $01F072. The weapons' eight ammunition counts ($FFA260) full ($3E8). */
void FillAmmo(void)
{
    for (uint16_t a = 0xA260; a < 0xA270; a += 2) wr16(a, 0x3E8);
}

/* $01F05E. The weapons' slots cleared, the ammunition full. */
void ResetAmmo(void)
{
    wr16(0xA24E, 0);
    wr16(0xA250, 0);
    wr16(0xA252, 0);
    wr16(0xA254, 0);
    wr16(0xA256, 0);
    FillAmmo();
}

/* $01F02E. The setup's texts and its six weapons (sub_131AE by each's place in the table at
 * $1F5EE, less 6). */
void DrawSetupScreen(void)
{
    sub_1F612();
    sub_1F6AC();
    sub_1F696();
    sub_1F70C();
    for (uint16_t i = 0; (int16_t)(i - 0xC) < 0; i += 2)
        sub_131AE(i, (uint16_t)(rom16(0x01F5EE + i) - 6));
}

/* $01EE9E. Mode $70, state 0 the screen's reset, the objects cleared, a fade from white, the
 * font, then the room's planes, the weapons, the player, the palette, the texts, a sound, mode
 * $74. */
void WeaponSetupInit(void)
{
    if (!rd16(v_modeState)) {
        wr16(SETUP_STATE, 0);
        wr8(0xFF31, 0);
        wr16(0xA22A, 2);
        ScreenReset();
        sub_1B746();
        wr16(v_fadeMode, 4);
        wr16(v_fadeLevel, 0xFFF4);
        wr16(v_fadeComponents, 0xE000);
        FadeStep();
        clr8((uint16_t)(v_vdpRegs + 3), 6);
        wr8(v_displayOn, 0);
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        FontDma();
        return;
    }
    wr16(v_mode, (uint16_t)(rd16(v_mode) + 4));
    wr16(v_modeState, 0);
    RunCommands(0x01EFB8);
    wr8(0x7001, 1);
    sub_10AFA(0, 0, 0x011326);
    sub_12B68();
    ResetAmmo();
    sub_14F06();
    ClearSetupBuffers();
    wr16(v_hintEffect, 0x20);
    wr16(v_hintState, 0);
    wr16(v_scrollLayout, 6);
    wr8(0xA95A, 2);
    wr16(0x8200, 0x7000);
    wr16(0x8202, 0x7000);
    wr16(0x8206, 0x7000);
    wr16(0x820A, rd16(v_health));
    wr16(0xA02A, 0x12);
    wr16(0xA410, 0xDA);
    wr16(0xA414, 0x130);
    wr16(v_scoreOn, 0x330);
    set8(0xA272, 0);
    wr16(0x808A, 0x8000);
    PaletteFromList(0x00B94E);
    DrawSetupScreen();
    sub_1319E();
    QueueSoundUnless1(0x8E);
    wr32(0x8130, 0x01400000);
    wr16(0x8134, 0);
    set8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0x80);
    FadeStep();
}

/* $01F12C. The setup's state routine, after sub_1F82E. */
void WeaponSetupState(void)
{
    sub_1F82E();
    call68k(0x01F14E + (uint32_t)(int16_t)rom16(0x01F140 + rd16(SETUP_STATE)));
}

/* $01F084. Mode $74, the player and the objects, the setup's state, the sprites, the fade, at a
 * fade's end the next state, or the game, stage 0 the story first (mode $34, a new game), else
 * the stage's ready screen (mode $3C). */
void WeaponSetup(void)
{
    MoveObjects();
    sub_13ADE();
    SpritesStart();
    DrawListStart();
    sub_13278();
    sub_12B6A();
    sub_14F98();
    sub_178FE();
    sub_19992();
    sub_1A29C();
    WeaponSetupState();
    DrawListEnd();
    BuildSprites();
    FadeStep();
    sub_103FA();
    wr16(v_gameFrames, (uint16_t)(rd16(v_gameFrames) + 1));
    if (bit8(v_fadeComponents, 0)) {
        clr8(v_fadeComponents, 0);
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        return;
    }
    if (!bit8(v_fadeComponents, 1)) return;
    clr8(v_fadeComponents, 1);
    if (!rd16(v_stage)) {
        wr32(0xA22C, 0x01E444);
        wr16(v_mode, 0x34);
        wr16(v_modeState, 0);
        sub_1B8CA();
        NewGame();
        return;
    }
    wr16(v_mode, 0x3C);
    wr16(v_modeState, 0);
    PaletteBlack();
}
