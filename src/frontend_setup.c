/* The weapon setup screen before a game (modes $70 and $74), the player stands in a room with
 * the weapons, the screen's states by $FFA29C (the words at $1F140, from $1F14E). Alien
 * Soldier's own code. */
#include "game.h"

#define SETUP_STATE 0xA29Cu              /* word, the screen's state, an index times 2 */

/* ($011256, inside LoadGameTiles) The font's tiles ($0ED7A4) to VRAM $2000 by a DMA made at
 * once, the Z80's bus held, with the interrupts masked, the DMA's words built under the queue's
 * head, then written to the VDP. */
void FontDma(void)
{
    uint16_t q = rd16(v_dmaQueue);
    q -= 2; wr16(q, 0x80);
    q -= 2; wr16(q, 0x6000);
    uint32_t src = 0x0ED7A4 >> 1;
    wr32(0x8040, src);
    uint8_t mid = rd8(0x8042), high = rd8(0x8041) & 0x7F;
    reg_d2 = (reg_d2 & 0xFFFFFF00u) | mid;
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
    DrawSetupTitle();
    FindControls();
    DrawControlsLine();
    DrawSetupLine3();
    for (uint16_t i = 0; (int16_t)(i - 0xC) < 0; i += 2)
        DrawIcon(i, (uint16_t)(rom16(0x01F5EE + i) - 6));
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
        ClearStageObjects();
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
    DrawScreen(0, 0, 0x011326);
    HudNothing();
    ResetAmmo();
    PlayerInit();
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
    wr16(v_timer, 0x330);
    set8(0xA272, 0);
    wr16(0x808A, 0x8000);
    PaletteFromList(0x00B94E);
    DrawSetupScreen();
    DrawWeaponIcon();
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
    /* charged by instruction (bsr.w 18, move.w, movea.w (d8,pc,d0.w) 14, adda.l # 16, jmp (a0)
     * 8), paid before each call, the state's rts returns to WeaponSetup */
    cpu_charge_insn(18);
    SetupFloor();
    cpu_charge_insn(12 + 14 + 16 + 8);
    call68k(0x01F14E + (uint32_t)(int16_t)rom16(0x01F140 + rd16(SETUP_STATE)));
}

/* $01F084. Mode $74, the player and the objects, the setup's state, the sprites, the fade, at a
 * fade's end the next state, or the game, stage 0 the story first (mode $34, a new game), else
 * the stage's ready screen (mode $3C). */
void WeaponSetup(void)
{
    /* charged by instruction (jsr abs.l 20, bsr.w 18, addq.w and bclr on abs.w 16 and 20), paid
     * before each call, the fit was 396 on entry */
    cpu_charge_insn(20);
    MoveObjects();
    cpu_charge_insn(20);
    CollideFrame();
    cpu_charge_insn(20);
    SpritesStart();
    cpu_charge_insn(20);
    DrawListStart();
    cpu_charge_insn(20);
    HudSprites(rd16(0xBE02));   /* (d0 as SpritesStart left it, the table's next sprite) */
    cpu_charge_insn(20);
    UpdateHud();
    cpu_charge_insn(20);
    PlayerFrame(0);
    cpu_charge_insn(20);
    WeaponsFrame(0xA400);    /* (a5 as PlayerFrame left it, the player) */
    cpu_charge_insn(20);
    RunShots();
    cpu_charge_insn(20);
    RunObjects();
    WeaponSetupState();
    cpu_charge_insn(20);
    DrawListEnd();
    cpu_charge_insn(20);
    BuildSprites();
    cpu_charge_insn(20);
    FadeStep();
    cpu_charge_insn(20);
    ScrollTables();
    wr16(v_gameFrames, (uint16_t)(rd16(v_gameFrames) + 1));
    if (bit8(v_fadeComponents, 0)) {
        cpu_charge_insn(16 + 20 + 8 + 16 + 16);           /* addq.w, bclr, beq.s, addq.w, rts */
        clr8(v_fadeComponents, 0);
        wr16(v_modeState, (uint16_t)(rd16(v_modeState) + 2));
        return;
    }
    if (!bit8(v_fadeComponents, 1)) { cpu_charge_insn(16 + 20 + 10 + 20 + 8 + 16); return; }
    clr8(v_fadeComponents, 1);
    if (!rd16(v_stage)) {
        /* bne.s, tst.w, bne.s, move.l #,abs.w 24, move.w #,abs.w, clr.w, jsr */
        cpu_charge_insn(16 + 20 + 10 + 20 + 10 + 12 + 8 + 24 + 16 + 16 + 20);
        wr32(0xA22C, 0x01E444);
        wr16(v_mode, 0x34);
        wr16(v_modeState, 0);
        PlayStageMusic();
        cpu_charge_insn(12);                              /* jmp abs.l */
        NewGame();
        return;
    }
    cpu_charge_insn(16 + 20 + 10 + 20 + 10 + 12 + 10 + 16 + 16 + 12);
    wr16(v_mode, 0x3C);
    wr16(v_modeState, 0);
    PaletteBlack();
}

/* (the code at $01B78C, which several routines jump to) A DMA into the queue from `src` to VRAM
 * `vram`, register 15 `step`, the length registers `length` (two register words). */
static void QueueVramDma(uint16_t vram, uint32_t src, uint16_t step, uint32_t length)
{
    uint16_t q = rd16(v_dmaQueue);
    q -= 2; wr16(q, (uint16_t)((vram >> 14) | 0x80));
    q -= 2; wr16(q, (uint16_t)((vram & 0x3FFF) + 0x4000));
    src >>= 1;
    wr32(0x8040, src);
    uint8_t mid = rd8(0x8042), high = rd8(0x8041) & 0x7F;
    reg_d2 = high;                               /* (moveq #0, the command's top bits, then move.b) */
    q -= 1; wr8(q, (uint8_t)src);
    q -= 1; wr8(q, 0x95);
    q -= 1; wr8(q, mid);
    q -= 1; wr8(q, 0x96);
    q -= 1; wr8(q, high);
    q -= 1; wr8(q, 0x97);
    q -= 2; wr16(q, step);
    q -= 4; wr32(q, length);
    wr16(v_dmaQueue, q);
}

/* $01F612. The setup's title. */
void DrawSetupTitle(void)
{
    DrawText(0xA100, 0x6294, 0x01F9FA);
}

/* (from $01F69A, in $01F696's routine) The controls' line in the tiles `tile`, and the chosen
 * layout ($FF812C, its byte from the table at $1F33A into v_controls, its name from $1F2D2),
 * lit while the state is 2. */
static void DrawControlsLineIn(uint16_t tile, int timed)
{
    /* timed (from $01F68A, by instruction), lea (d16,pc) 8, nop 4, move.w #,d4 8, jsr abs.l
     * 20, then bra.s 10, move.w abs.w 12, lea 8, move.b (d8,a0,d1.w),abs.w 22, asl.w #2 10,
     * lea 8, movea.l (d8,a0,d1.w) 18, move.w # 8, cmpi.w #,abs.w 16, beq.s 10 or 8 and
     * move.w # 8, move.w #,d4 8, jmp abs.l 12 */
    if (timed) cpu_charge_insn(8 + 4 + 8 + 20);
    DrawText(tile, 0x680E, 0x01FA74);
    if (timed)
        cpu_charge_insn(10 + 12 + 8 + 22 + 10 + 8 + 18 + 8 + 16 + (rd16(0xA29C) == 2 ? 10 : 16)
                        + 8 + 12);
    uint16_t i = rd16(0x812C);
    wr8(v_controls, rom8(0x01F33A + (uint32_t)(int16_t)i));
    uint32_t name = rom32(0x01F2D2 + (uint32_t)(int16_t)(uint16_t)(i << 2));
    DrawText(rd16(0xA29C) == 2 ? 0xE100 : 0x8100, 0x6830, name);
}

/* (the code at $01F68A) The controls' line, lit while the state is 2. */
void DrawControlsLineLit(void)
{
    /* by instruction (move.w # 8, cmpi.w #,abs.w 16, beq.s 10 or 8 and move.w # 8) */
    cpu_charge_insn(8 + 16 + (rd16(0xA29C) == 2 ? 10 : 16));
    DrawControlsLineIn(rd16(0xA29C) == 2 ? 0xE100 : 0x8100, 1);
}

/* $01F696. The controls' line, not lit. */
void DrawControlsLine(void)
{
    DrawControlsLineIn(0x8100, 0);
}

/* $01F6AC. The controls' layout (v_controls) found in the table at $1F33A, its place into
 * $FF812D (none, the first, v_controls 0). */
void FindControls(void)
{
    uint8_t c = rd8(v_controls);
    uint16_t i = 0;
    int k;
    for (k = 0; k < 26; k++) {
        if (rom8(0x01F33A + (uint32_t)k) == c) break;
        i++;
    }
    if (k == 26) wr8(v_controls, 0);
    wr8(0x812D, (uint8_t)i);
}

/* $01F70C. The setup's third line, not lit. */
void DrawSetupLine3(void)
{
    DrawText(0x8100, 0x690E, 0x01FB52);
}

/* (the code at $01F700) The setup's third line, lit while the state is 4. */
void DrawSetupLine3Lit(void)
{
    /* by instruction (move.w # 8, cmpi.w #,abs.w 16, beq.s 10 or 8 and move.w # 8, lea 8,
     * nop 4, move.w # 8, jmp abs.l 12) */
    cpu_charge_insn(8 + 16 + (rd16(0xA29C) == 4 ? 10 : 16) + 8 + 4 + 8 + 12);
    DrawText(rd16(0xA29C) == 4 ? 0xE100 : 0x8100, 0x690E, 0x01FB52);
}

/* $01F720. Plane B's y ($FFA90C) 4 nearer $FF812A, returns whether it moved. */
int ScrollToward(void)
{
    /* by instruction (move.w and cmp.w abs.w 12 each, beq.s, bmi.s, addq or subq.w abs.w 16,
     * moveq 4, rts 16) */
    uint16_t y = rd16(0xA90C);
    if (y == rd16(0x812A)) { cpu_charge_insn(12 + 12 + 10 + 16); return 0; }
    if ((int16_t)(y - rd16(0x812A)) < 0) {
        wr16(0xA90C, (uint16_t)(rd16(0xA90C) + 4));
        cpu_charge_insn(12 + 12 + 8 + 10 + 16 + 4 + 16);
    } else {
        wr16(0xA90C, (uint16_t)(rd16(0xA90C) - 4));
        cpu_charge_insn(12 + 12 + 8 + 8 + 16 + 4 + 16);
    }
    return 1;
}

/* a sprite into the ready list, y, size, tile, x */
static uint16_t ReadySprite(uint16_t at, uint16_t size, uint16_t tile, uint16_t x)
{
    wr16(at, 0x146);
    wr16((uint16_t)(at + 2), size);
    wr16((uint16_t)(at + 4), tile);
    wr16((uint16_t)(at + 6), x);
    return (uint16_t)(at + 8);
}

/* $01F73C. Three arrows' sprites, on the frames with bit 3 of $FFA001. */
void SetupArrows3(void)
{
    /* by instruction (btst #,abs.w 16, bne.s, rts 16, movea.w # 8, movea.w 4, move.w # 8, the
     * sprites' move.w to (a1)+ 8 or 12, jmp abs.l 12) */
    if (!bit8(0xA001, 3)) { cpu_charge_insn(16 + 8 + 16); return; }
    cpu_charge_insn(16 + 10 + 8 + 4 + 8 + 3 * (8 + 12 + 12 + 12) + 12 + 12);
    uint16_t at = 0xA100;
    at = ReadySprite(at, 0xC00, 0xC2D4, 0x158);
    at = ReadySprite(at, 0xC00, 0xC2D8, 0x178);
    at = ReadySprite(at, 0x400, 0xC2DC, 0x198);
    wr16(at, 0xFFFF);
    DrawSpriteList(0xFFFFA100);
}

/* $01F784. Two arrows' sprites, on the frames with bit 3 of $FFA001. */
void SetupArrows2(void)
{
    /* by instruction, as SetupArrows3 */
    if (!bit8(0xA001, 3)) { cpu_charge_insn(16 + 8 + 16); return; }
    cpu_charge_insn(16 + 10 + 8 + 4 + 8 + 2 * (8 + 12 + 12 + 12) + 12 + 12);
    uint16_t at = 0xA100;
    at = ReadySprite(at, 0xC00, 0xC2DE, 0x164);
    at = ReadySprite(at, 0xC00, 0xC2E2, 0x184);
    wr16(at, 0xFFFF);
    DrawSpriteList(0xFFFFA100);
}

/* $01F7BE. Two colours of line 3 ($FFE362, $FFE364) flashing, from the tables at $1F7E6 and
 * $1F7F6 by $FF8134 (2 less each frame), then blinking with the frames. */
void SetupFlash(void)
{
    /* by instruction (move.w abs.w 12, bne.s, subq.w abs.w 16 or btst #,abs.w 16, bne.s,
     * addq 4 and bra.s 10, andi.w 8, move.w (d8,pc,d0.w),abs.w 22 twice, rts 16) */
    uint16_t i = rd16(0x8134);
    uint32_t c = 12 + 8 + 44 + 16;
    if (i) {
        wr16(0x8134, (uint16_t)(rd16(0x8134) - 2));
        c += 10 + 16;
    } else if (!bit8(0xA281, 0)) {
        i = 2;
        c += 8 + 16 + 8 + 4 + 10;
    } else {
        c += 8 + 16 + 10;
    }
    cpu_charge_insn(c);
    i &= 0xE;
    wr16(0xE362, rom16(0x01F7E6 + i));
    wr16(0xE364, rom16(0x01F7F6 + i));
}

/* $01F9C4. A cell of the floor's tile pixels at $FF9400 (`at` its row and column), its
 * bytes 4-$1C `a`, `b` at $10. */
void FloorCell(uint16_t at, uint8_t a, uint8_t b)
{
    uint16_t o = (uint16_t)((uint16_t)((at & 0xFFF8) << 2) + (((int16_t)at >> 1) & 3) + 0x9400);
    wr8((uint16_t)(o + 4), a);
    wr8((uint16_t)(o + 8), a);
    wr8((uint16_t)(o + 0xC), a);
    wr8((uint16_t)(o + 0x10), b);
    wr8((uint16_t)(o + 0x14), a);
    wr8((uint16_t)(o + 0x18), a);
    wr8((uint16_t)(o + 0x1C), a);
}

/* $01F82E. The room's floor in perspective, its depth $FF8130 (16.16) moving (back from state
 * $A on), two colours by it, the floor's lines' offsets at $FF9C1E and $FF9C80, its tiles drawn
 * at $FF9400 and queued for VRAM $7000. Each line's step is the long d1, whose low word the
 * cells' colours replace (as the 68k's word writes do). */
void SetupFloor(void)
{
    /* charged by instruction (the 68000's times), its loops run by the zoom at $8130 */
    uint32_t cy = 16;
    if ((int16_t)(rd16(0xA29C) - 0xA) >= 0) {
        wr32(0x8130, rd32(0x8130) + 0x18000);
        cy += 10 + 32 + 24;
        if ((int32_t)(rd32(0x8130) - 0x1500000) >= 0) { wr32(0x8130, 0xB00000); cy += 8 + 24; }
        else cy += 10;
    } else {
        wr32(0x8130, rd32(0x8130) - 0x18000);
        cy += 8 + 32 + 24;
        if ((int32_t)(rd32(0x8130) - 0xB00000) < 0) { wr32(0x8130, 0x1500000); cy += 8 + 24 + 10; }
        else cy += 10;
    }
    cy += 104 + 97 * 22 + 4 + 66;
    uint16_t c = (uint16_t)((uint16_t)((int16_t)rd16(0x8130) >> 3) - 0x16) & 0x1E;
    wr16(0xE37C, rom16(0x01F81A + c));
    wr16(0xE37E, rom16(0x01F806 + c));
    uint16_t w = 1;
    for (uint16_t a = 0x9C1E; a < 0x9C1E + 2 * 0x61; a += 2) {
        wr16(a, w);
        w = (uint16_t)(w - 2);
    }
    uint32_t d0 = rd32(0x8130) - 0xA00000, d1 = d0;
    d0 -= d0 >> 1;
    do {
        uint16_t h = (uint16_t)(d0 >> 16);
        wr16((uint16_t)(0x9C80 + (int16_t)(h & 0xFFFE)), (uint16_t)-(uint16_t)(h + 6));
        wr16((uint16_t)(0x9C80 + (int16_t)((uint16_t)-(uint16_t)(h + 2) & 0xFFFE)), (uint16_t)(h + 4));
        d0 += d1;
        cy += 120;
    } while ((int32_t)(d0 - 0x600000) < 0);
    cy += -2 + 42;
    d0 = rd32(0x8130);
    d1 = d0;
    d0 -= d0 >> 1;
    do {
        uint16_t h = (uint16_t)(d0 >> 16);
        wr16((uint16_t)(0x9C80 + (int16_t)(h & 0xFFFE)), (uint16_t)-(uint16_t)(h + 2));
        wr16((uint16_t)(0x9C80 + (int16_t)((uint16_t)-(uint16_t)(h + 2) & 0xFFFE)), (uint16_t)(h - 8));
        d0 += d1;
        cy += 120;
    } while ((int32_t)(d0 - 0x600000) < 0);
    cy += -2 + 32 + 20 * 106 + 4 + 58;
    for (uint16_t a = 0x9400; a < 0x9400 + 20 * 0x20; a += 0x20) {
        wr32(a, 0xEEEEEEEE);
        wr32((uint16_t)(a + 4), 0);
        wr32((uint16_t)(a + 8), 0);
        wr32((uint16_t)(a + 0xC), 0);
        wr32((uint16_t)(a + 0x10), 0xFFFFFFFF);
        wr32((uint16_t)(a + 0x14), 0);
        wr32((uint16_t)(a + 0x18), 0);
        wr32((uint16_t)(a + 0x1C), 0);
    }
    d0 = rd32(0x8130) - 0xA00000;
    d1 = d0;
    d0 -= d0 >> 1;
    do {
        uint16_t h = (uint16_t)(d0 >> 16);
        uint8_t a, b;
        if (h & 1) {
            d1 = (d1 & 0xFFFF0000) | 0xF;
            a = 0xF;
            b = 0xF;
        } else {
            d1 = (d1 & 0xFFFF0000) | 0xF0;
            a = 0xF0;
            b = 0xFF;
        }
        cy += 4 + 10 + (h & 1 ? 34 : 26) + 18;  /* swap, btst, the colours, bsr.s */
        cpu_charge_insn(cy);
        cy = 0;
        FloorCell(h, a, b);
        cy += 4 + 8 + 14 + 10;                      /* swap, add.l, cmpi.l, bmi.s */
        d0 += d1;
    } while ((int32_t)(d0 - 0xA00000) < 0);
    cy += -2 + 42;
    d0 = rd32(0x8130);
    d1 = d0;
    d0 -= d0 >> 1;
    do {
        uint16_t h = (uint16_t)(d0 >> 16);
        uint8_t a, b;
        if (h & 1) {
            d1 = (d1 & 0xFFFF0000) | 0xE;
            a = 0xE;
            b = 0xFE;
        } else {
            d1 = (d1 & 0xFFFF0000) | 0xE0;
            a = 0xE0;
            b = 0xEF;
        }
        cy += 4 + 10 + (h & 1 ? 34 : 26) + 18;  /* swap, btst, the colours, bsr.s */
        cpu_charge_insn(cy);
        cy = 0;
        FloorCell(h, a, b);
        cy += 4 + 8 + 14 + 10;                      /* swap, add.l, cmpi.l, bmi.s */
        d0 += d1;
    } while ((int32_t)(d0 - 0xA00000) < 0);
    /* the setup's tail (movea.w, move.w, move.w, move.l, jmp abs.l 48) and the code at $01B78C
     * by its listing (262 with its rts) */
    cpu_charge_insn(cy - 2 + 48 + 262);
    QueueVramDma(0x7000, 0xFFFF9400, 0x8F02, 0x94019340);
}

/* $01F496. The weapons' choice, A, C or Start the next slot (after the fourth, the next
 * state), B the slot before (its weapon back), the pad's directions move the slot's weapon in
 * the 3x2 grid. The six weapons' names drawn, the chosen one lit in state 0. */
void SetupChoose(void)
{
    /* charged by instruction (the 68000's times, jsr abs.l 20, addq/subq.w and cmpi.w on abs.w
     * 16, move.w abs.w,abs.w 24, btst #,abs.w 16, move.w (d8,a1,d1.w) 14, movea.l (d8,a1,d1.w)
     * 18), paid before each call, the fit was 1,578 on entry, 322 on leaving */
    uint32_t c = 12 + 8;
    if (rd8(v_padPressed) & 0xE0) {
        cpu_charge_insn(c + 8 + 16 + 8 + 20);
        wr16(0x8134, 0xE);
        QueueSoundUnless2(0xDF);
        wr16(0xA24E, (uint16_t)(rd16(0xA24E) + 2));
        c = 16 + 16;
        if ((int16_t)(rd16(0xA24E) - 8) >= 0) {
            c += 8 + 16 + 16 + 16 + 16;
            wr16(0xA24E, 6);
            wr16(0xA29C, (uint16_t)(rd16(0xA29C) + 2));
            wr16(0x812A, 0xFFE0);
            wr16(0xA02A, 0x14);
        } else c += 10;
    } else c += 10;
    c += 12;
    int back = 0;
    if (!rd16(0xA24E)) c += 10;
    else if (c += 8 + 16, !(rd8(v_padPressed) & 0x10)) c += 10;
    else { c += 8; back = 1; }
    if (back) {
        cpu_charge_insn(c + 16 + 8 + 20);
        wr16(0x8134, 0xE);
        QueueSoundUnless2(0xDE);
        wr16(0xA24E, (uint16_t)(rd16(0xA24E) - 2));
        c = 16;
        if ((int16_t)rd16(0xA24E) < 0) { wr16(0xA24E, 0); c += 8 + 16; } else c += 10;
        wr16(0x8128, rd16((uint16_t)(0xA250 + rd16(0xA24E))));
        wr16(0x803C, rd16(0xA24E));
        wr16(0x8238, 0);
        cpu_charge_insn(c + 12 + 12 + 16 + 20 + 16 + 20);
        WeaponTake();
        c = 10;                                           /* bra.w */
    } else {
        wr16(0x803C, rd16(0xA24E));
        c += 20 + 12 + 8 + 12 + 8 + 4;   /* move.w abs.w,abs.w 20 */
        uint16_t row = rd16(0x8128) & 0xC, col = rd16(0x8128) & 2, moved = 0;
        uint8_t p = rd8(v_padPressed);
        c += 4;
        if (!row) c += 10;
        else if (c += 8 + 16, !(p & 1)) c += 10;
        else { c += 8 + 4 + 4; row = (uint16_t)(row - 4); moved++; }
        c += 8;
        if (row == 8) c += 10;
        else if (c += 8 + 16, !(p & 2)) c += 10;
        else { c += 8 + 4 + 4; row = (uint16_t)(row + 4); moved++; }
        c += 4;
        if (col) c += 10;
        else if (c += 8 + 16, !(p & 8)) c += 10;
        else { c += 8 + 4 + 4; col = (uint16_t)(col + 2); moved++; }
        c += 4;
        if (!col) c += 10;
        else if (c += 8 + 16, !(p & 4)) c += 10;
        else { c += 8 + 4 + 4; col = (uint16_t)(col - 2); moved++; }
        wr16(0x8128, (uint16_t)(col + row));
        wr16((uint16_t)(0xA250 + rd16(0xA24E)), rd16(0x8128));
        wr16(0x8040, moved);
        cpu_charge_insn(c + 4 + 12 + 12 + 12 + 12 + 8 + 12 + 20);
        DrawWeaponIcon();
        c = 12 + 4;
        if (rd16(0x8040)) {
            cpu_charge_insn(c + 8 + 8 + 20);
            QueueSoundUnless2(0xDB);
            wr16(0x8238, 0);
            cpu_charge_insn(16 + 20);
            WeaponTake();
            c = 0;
        } else c += 10;
    }
    wr16(0x8040, 0);
    c += 16;
    do {
        uint16_t i = rd16(0x8040);
        uint16_t tile = 0x8100;
        c += 12 + 8 + 12;
        if (rd16(0xA29C)) c += 10;
        else if (c += 8 + 12, i != rd16(0x8128)) c += 10;
        else { c += 8 + 8; tile = 0xE100; }
        uint16_t vram = rom16(0x01F5EE + i);
        cpu_charge_insn(c + 8 + 4 + 14 + 8 + 18 + 20);
        DrawText(tile, vram, rom32(0x01F5EE + 0xC + (uint16_t)(i << 1)));
        wr16(0x8040, (uint16_t)(rd16(0x8040) + 2));
        c = 16 + 16 + (rd16(0x8040) != 0xC ? 10 : 8);
    } while (rd16(0x8040) != 0xC);
    cpu_charge_insn(c + 16);
}

/* $01F14E. State 0, the weapons, once the plane is in place, the choice, the cursor's sprite
 * (its place from the tables at $1F1A6 and $1F19A) on odd frames. */
void SetupWeapons(void)
{
    /* charged by instruction (bsr.w 18, bne.w 10 or 12 (to an rts), move.w #,abs.w 16, btst
     * #,abs.w 16, move.w (d8,pc,d0.w),(a1)+ 18, jmp abs.l 12), paid before each call, the fit
     * was 214 on entry, 18 on leaving */
    cpu_charge_insn(18);
    SetupArrows3();
    cpu_charge_insn(18);
    SetupFlash();
    cpu_charge_insn(18);
    if (ScrollToward()) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(12 + 16 + 18);
    wr16(0xA02A, 0x12);
    FillAmmo();
    cpu_charge_insn(18);
    SetupChoose();
    if (!bit8(0xA281, 0)) { cpu_charge_insn(16 + 8 + 16); return; }
    cpu_charge_insn(16 + 10 + 8 + 4 + 12 + 18 + 12 + 12 + 18 + 12 + 12);
    uint16_t i = rd16(0x8128);
    wr16(0xA100, rom16(0x01F1A6 + i));
    wr16(0xA102, 0xB00);
    wr16(0xA104, 0xC6F0);
    wr16(0xA106, rom16(0x01F19A + i));
    wr16(0xA108, 0xFFFF);
    DrawSpriteList(0xFFFFA100);
}

/* $01F238. State 2, the controls, left and right the layout (0-$19), down, A, C or Start the
 * next state, up or B the one before, the line drawn. */
void SetupControls(void)
{
    /* by instruction, paid before each call (bsr.w 18, bne.w 10 or 12 (to an rts 16), jsr
     * abs.l 20, btst #,abs.w 16, btst #,d0 10, cmpi.w and cmp.w 8 and 12, the writes to abs.w
     * 12 to 20, bra.w 10) */
    cpu_charge_insn(18);
    SetupArrows3();
    cpu_charge_insn(18);
    SetupFlash();
    cpu_charge_insn(18);
    if (ScrollToward()) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(12 + 18);
    FillAmmo();
    uint32_t c = 12;
    uint16_t i = rd16(0x812C);
    if (!i) c += 10;
    else if (!(rd8(v_padPressed) & 4)) c += 8 + 16 + 10;
    else { i--; c += 8 + 16 + 8 + 4; }
    c += 8;
    if ((int16_t)(i - 0x19) >= 0) c += 10;
    else if (!(rd8(v_padPressed) & 8)) c += 8 + 16 + 10;
    else { i++; c += 8 + 16 + 8 + 4; }
    c += 12;
    if (i != rd16(0x812C)) {
        wr16(0x812C, i);
        cpu_charge_insn(c + 8 + 12 + 8 + 20);
        c = 0;
        QueueSoundUnless2(0xDB);
    } else c += 10;
    uint8_t p = rd8(v_padPressed);
    c += 12 + 10;
    if ((p & 2) || (p & 0xE0)) {
        c += (p & 2) ? 10 : 8 + 8 + 8;
        wr16(0x8134, 0xE);
        wr16(0xA29C, (uint16_t)(rd16(0xA29C) + 2));
        wr16(0x812A, (uint16_t)(rd16(0x812A) - 0x10));
        cpu_charge_insn(c + 16 + 16 + 20 + 8 + 20);
        c = 0;
        QueueSoundUnless2(0xAD);
        c += 10;
    } else {
        c += 8 + 8 + 10 + 16;
        if (rd8(v_padPressed) & 1) c += 10;
        else if (rd8(v_padPressed) & 0x10) c += 8 + 16 + 12;
        else c += 8 + 16 + 10;
        if ((rd8(v_padPressed) & 1) || (rd8(v_padPressed) & 0x10)) {
            wr16(0x8134, 0xE);
            wr16(0xA29C, (uint16_t)(rd16(0xA29C) - 2));
            wr16(0x812A, 0);
            c += 16 + 16 + 16 + 10;
        }
    }
    cpu_charge_insn(c);
    DrawControlsLineLit();
}

/* $01F356. State 4, the third line, A, C or Start the next state (plane B's strips from the
 * start), up or B the one before, the line drawn. */
void SetupMore(void)
{
    /* by instruction, paid before each call (as SetupControls) */
    cpu_charge_insn(18);
    SetupArrows3();
    cpu_charge_insn(18);
    SetupFlash();
    cpu_charge_insn(18);
    if (ScrollToward()) { cpu_charge_insn(10 + 16); return; }
    cpu_charge_insn(12 + 18);
    FillAmmo();
    uint32_t c = 12 + 8;
    if (rd8(v_padPressed) & 0xE0) {
        wr16(0x8134, 0xE);
        wr16(0xA29C, (uint16_t)(rd16(0xA29C) + 2));
        wr16(0xA940, 0x6000);
        wr16(0xA944, 0x1F);
        wr16(0xA946, 0);
        c += 8 + 16 + 16 + 16 + 16 + 16 + 10;
    } else {
        c += 10 + 16;
        if (rd8(v_padPressed) & 1) c += 10;
        else if (rd8(v_padPressed) & 0x10) c += 8 + 16 + 12;
        else c += 8 + 16 + 10;
        if ((rd8(v_padPressed) & 1) || (rd8(v_padPressed) & 0x10)) {
            wr16(0x8134, 0xE);
            wr16(0xA29C, (uint16_t)(rd16(0xA29C) - 2));
            wr16(0x812A, (uint16_t)(rd16(0x812A) + 0x10));
            c += 16 + 16 + 20 + 10;
        }
    }
    cpu_charge_insn(c);
    DrawSetupLine3Lit();
}

/* $01F3B8. State 6, plane B redrawn, four strips a frame, then the next state, the plane's y 0. */
void SetupClear(void)
{
    FillNextRow();
    FillNextRow();
    FillNextRow();
    FillNextRow();
    if ((int16_t)rd16(0xA944) >= 0) return;
    wr16(0xA29C, (uint16_t)(rd16(0xA29C) + 2));
    wr16(0xA02A, 0);
    wr16(0xA90C, 0);
}

/* $01F3E6. State 8, the confirmation's eight texts (the table at $1F424), its palette. */
void SetupConfirm(void)
{
    wr16(0xA29C, (uint16_t)(rd16(0xA29C) + 2));
    wr16(0x8040, 0);
    do {
        uint16_t i = rd16(0x8040);
        DrawText(rom16(0x01F424 + i), rom16(0x01F426 + i), rom32(0x01F428 + i));
        wr16(0x8040, (uint16_t)(rd16(0x8040) + 8));
    } while (rd16(0x8040) != 0x40);
    PaletteFromList(0x00B954);
}

/* $01F464. State $A, Start begins the game (a fade to white, a sound). */
void SetupStart(void)
{
    /* by instruction, paid before each call (bsr.w 18, btst #,abs.w 16, bne.s, rts 16, the
     * writes to abs.w 16, move.b # 8, jsr abs.l 20, bra.w 10 into FillAmmo) */
    cpu_charge_insn(18);
    SetupArrows2();
    if (!(rd8(v_padPressed) & 0x80)) { cpu_charge_insn(16 + 8 + 16); return; }
    wr16(0xA29C, (uint16_t)(rd16(0xA29C) + 2));
    wr16(v_fadeMode, 2);
    wr16(v_fadeLevel, 0);
    wr16(v_fadeComponents, 0xE000);
    cpu_charge_insn(16 + 10 + 16 + 16 + 16 + 16 + 8 + 20);
    QueueSound(1);
    cpu_charge_insn(10);
    FillAmmo();
}

/* $01F494. State $C, nothing (the fade to the game runs). */
void SetupDone(void)
{
}
