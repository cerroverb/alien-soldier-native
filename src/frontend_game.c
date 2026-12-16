/* A stage's frame and the pieces around it, the objects moved by their speeds and the camera, the
 * draw list's bounds, the stage's number in BCD, the planes' shake, a new game's settings, the
 * stages' times. Alien Soldier's own code. */
#include "game.h"

#define PLAYER 0xA400u                   /* the player's object */
#define DRAW_END 0xF758u                 /* word, the draw list's end (v_drawList + 2 per object) */
#define FLIP_BITS 0x8092u                /* word, bits the sprites' attributes take this frame */
#define CAMERA 0xA900u                   /* words, the camera's x (+0), y (+4) */
#define CAMERA_LAST 0xA928u              /* words, last frame's x (+0), y (+4) */
#define CAMERA_DELTA 0xA910u             /* words, the camera's move this frame, x (+0), y (+4) */
#define CAMERA_LOCK 0xA959u              /* bit 6, x does not move the objects, bit 7, y */
#define SPLIT_TIMES 0xAA00u              /* words, by stage, v_timer at the stage's message */
#define CLEAR_TIMES 0xAA80u              /* words, by stage, v_timer at the stage's end */
#define VISITS 0xAB00u                   /* words, by stage, the times its results were seen */
#define STAGE_TIMES 0x01CE4Cu            /* words, by stage, the time a stage starts with */

/* $01C8B2. The stage's number in BCD (1-50) into $FF8232, returns d0, the stage's index. */
uint16_t StageBcd(void)
{
    uint16_t i = (uint16_t)((int16_t)rd16(v_stage) >> 1);
    wr8(0x8232, rom8(0x01C8C0 + (uint32_t)(int16_t)i));
    return i;
}

/* $01C8F2. The draw list emptied (unless the frame is frozen). */
void DrawListStart(void)
{
    if ((int8_t)rd8(v_paletteOff) < 0) { cpu_charge_insn(12 + 10 + 16); return; }
    cpu_charge_insn(12 + 12 + 16 + 16);                   /* (the 68000's times) */
    wr16(DRAW_END, 0xED00);
}

/* $01C902. The draw list's count from its end (unless the frame is frozen). */
void DrawListEnd(void)
{
    if ((int8_t)rd8(v_paletteOff) < 0) { cpu_charge_insn(12 + 10 + 16); return; }
    cpu_charge_insn(12 + 12 + 12 + 8 + 8 + 12 + 16);      /* (the 68000's times) */
    wr16(v_drawCount, (uint16_t)((uint16_t)(rd16(DRAW_END) - 0xED00) >> 1));
}

/* $01CA86. The player (bit 3 of `flags`), x by its speed and the stage's ($FF8240, a quarter of
 * it with bit 1 of $FF8244), within the limit $FFA938 either way, (bit 2) y by its speed and the
 * stage's ($FF830A), within $FFA93C. */
void MovePlayer(uint16_t obj, uint8_t flags)
{
    /* charged by instruction (the fit was 284) */
    uint32_t c = 6 + 6 + 16;                              /* the two btst Dn,Dn, the rts */
    if (flags & (1 << 3)) {
        uint32_t speed = rd32((uint16_t)(obj + 0x18));
        uint32_t stage = rd32(0x8240);
        c += 8 + 16 + 16 + 16 + 8 + 16 + 4 + 24;
        if (bit8(0x8244, 1)) { stage = (uint32_t)((int32_t)stage >> 2); c += 8 + 12; } else c += 10;
        speed += stage;
        uint32_t limit = rd32(0xA938);
        if ((int32_t)speed >= 0) {
            c += 8 + 6;
            if ((int32_t)(speed - limit) >= 0) { speed = limit; c += 8 + 4 + 10; } else c += 10;
        } else {
            limit = (uint32_t)-limit;
            c += 10 + 6 + 6;
            if ((int32_t)(speed - limit) < 0) { speed = limit; c += 8 + 4; } else c += 10;
        }
        wr32((uint16_t)(obj + 0x10), rd32((uint16_t)(obj + 0x10)) + speed);
    } else c += 10;
    if (flags & (1 << 2)) {
        uint32_t speed = rd32((uint16_t)(obj + 0x1C)) + rd32(0x830A);
        uint32_t limit = rd32(0xA93C);
        c += 8 + 16 + 18 + 16 + 4 + 24;
        if ((int32_t)speed >= 0) {
            c += 8 + 6;
            if ((int32_t)(speed - limit) >= 0) { speed = limit; c += 8 + 4 + 10; } else c += 10;
        } else {
            limit = (uint32_t)-limit;
            c += 10 + 6 + 6;
            if ((int32_t)(speed - limit) < 0) { speed = limit; c += 8 + 4; } else c += 10;
        }
        wr32((uint16_t)(obj + 0x14), rd32((uint16_t)(obj + 0x14)) + speed);
    } else c += 10;
    cpu_charge_insn(c);
}

/* $01CAE4. An object that moves with the camera (bit 0 of `flags`), x less dx, y plus dy. */
void MoveWithCamera(uint16_t obj, uint8_t flags, uint16_t dx, uint16_t dy)
{
    if (!(flags & 1)) return;
    wr16((uint16_t)(obj + 0x10), (uint16_t)(rd16((uint16_t)(obj + 0x10)) - dx));
    wr16((uint16_t)(obj + 0x14), (uint16_t)(rd16((uint16_t)(obj + 0x14)) + dy));
}

/* $01CAF2. The player kept on the screen, x in $90-$1AF (unless bit 1 of $FF8245), y $98 or
 * more (unless bit 2). */
void KeepPlayerOnScreen(uint16_t obj)
{
    uint16_t x = (uint16_t)(obj + 0x10), y = (uint16_t)(obj + 0x14);
    if (!bit8(0x8245, 1)) {
        if ((int16_t)(rd16(x) - 0x90) < 0) wr16(x, 0x90);
        else if ((int16_t)(rd16(x) - 0x1B0) >= 0) wr16(x, 0x1AF);
    }
    if (!bit8(0x8245, 2)) {
        if ((int16_t)(rd16(y) - 0x98) < 0) wr16(y, 0x98);
    }
}

/* $01C97A. The objects moved (unless the frame is frozen), the sprites' flip bits by the frame,
 * the camera's move since the last frame, the player and each object in the draw list by their
 * flags (byte +2), bit 3 x by its speed, bit 2 y by its speed, bit 0 against the camera's move
 * (when the camera moved). */
void MoveObjects(void)
{
    /* charged by instruction (the 68000's times, the calls' bsr.w 18 here, the callees' time
     * theirs), the oracle's own time is this count plus the bus refresh (median 36 cycles over) */
    if ((int8_t)rd8(v_paletteOff) < 0) { cpu_charge_insn(12 + 8 + 16); return; }
    uint32_t t = 12 + 10 + 12 + 12 + 8 + 8 + 22 + 12 + 12 + 12 + 12 + 12 + 12 + 20 + 20;
    wr16(FLIP_BITS, rom16(0x01C972 + (uint16_t)((uint16_t)(rd16(v_gameFrames) << 1) & 6)));
    uint16_t dx = (uint16_t)(rd16(CAMERA) - rd16(CAMERA_LAST));
    uint16_t dy = (uint16_t)(rd16(CAMERA + 4) - rd16(CAMERA_LAST + 4));
    wr16(CAMERA_DELTA, dx);
    wr16(CAMERA_DELTA + 4, dy);
    wr16(CAMERA_LAST, rd16(CAMERA));
    wr16(CAMERA_LAST + 4, rd16(CAMERA + 4));
    if (bit8(CAMERA_LOCK, 6)) { dx = 0; t += 16 + 8 + 4; } else t += 16 + 10;
    if (bit8(CAMERA_LOCK, 7)) { dy = 0; t += 16 + 8 + 4; } else t += 16 + 10;
    int camera = dx != 0 || dy != 0;
    t += dx ? 4 + 10 : 4 + 8 + 4 + (dy ? 12 : 10);        /* (beq.w, 12 when it falls through) */
    uint8_t flags = rd8(PLAYER + 2);
    reg_d2 = (reg_d2 & 0xFFFFFF00u) | flags;
    t += (camera ? 24 : 16) + 8 + 12;
    if (flags) {                                          /* (paid before each bsr.w, as the cartridge runs) */
        cpu_charge_insn(t + 8 + 18);
        t = 0;
        MovePlayer(PLAYER, flags);
        if (camera) { cpu_charge_insn(18); MoveWithCamera(PLAYER, flags, dx, dy); }
        cpu_charge_insn(18);
        KeepPlayerOnScreen(PLAYER);
    } else t += 10;
    uint16_t n = rd16(v_drawCount);
    t += 12;
    if (!n) { cpu_charge_insn(t + 10 + 16); return; }
    t += 8 + 4 + 8;
    n--;
    uint16_t list = v_drawList;
    do {
        uint16_t obj = rd16(list);
        list += 2;
        flags = rd8((uint16_t)(obj + 2));
        reg_d2 = (reg_d2 & 0xFFFFFF00u) | flags;
        t += 8 + 12 + (n ? 10 : 14);                      /* the fetch, the test, dbf */
        if (!flags) { t += 10; continue; }
        t += 8 + 6 + 6;
        if (flags & (1 << 3)) { t += 8 + 16 + 24; wr32((uint16_t)(obj + 0x10), rd32((uint16_t)(obj + 0x10)) + rd32((uint16_t)(obj + 0x18))); } else t += 10;
        if (flags & (1 << 2)) { t += 8 + 16 + 24; wr32((uint16_t)(obj + 0x14), rd32((uint16_t)(obj + 0x14)) + rd32((uint16_t)(obj + 0x1C))); } else t += 10;
        if (camera) {
            t += 6;
            if (flags & 1) {
                t += 8 + 16 + 16;                         /* (sub.w d0,$10(a5), add.w d1,$14(a5), 8 and the d16(An) ea's 8) */
                wr16((uint16_t)(obj + 0x10), (uint16_t)(rd16((uint16_t)(obj + 0x10)) - dx));
                wr16((uint16_t)(obj + 0x14), (uint16_t)(rd16((uint16_t)(obj + 0x14)) + dy));
            } else t += 10;
        }
    } while (n-- != 0);
    cpu_charge_insn(t + 16);
}

/* $01CB5A. The planes' shake (unless the frame is frozen), last frame's offsets to the scroll
 * ($FF8086, $FF8088), each plane's level ($FFA010, $FFA014) is its offset on two frames of four,
 * 0 on the others, and goes down one every 8 frames. */
void PlaneShake(void)
{
    if ((int8_t)rd8(v_paletteOff) < 0) { cpu_charge_insn(12 + 10 + 16); return; }
    uint32_t c = 12 + 8 + 20 + 20 + 12 + 12;   /* move.w abs.w,abs.w 20 */
    wr16(v_cameraY, rd16(0xA012));
    wr16(0x8088, rd16(0xA016));
    uint16_t frames = rd16(v_gameFrames);
    if (!rd16(0xA010)) {
        wr16(0xA012, 0);
        c += 8 + 16 + 10;
    } else if (frames & 2) {
        wr16(0xA012, 0);
        c += 10 + 10 + 10 + 16 + 10;
    } else {
        c += 10 + 10 + 8 + 4 + 8;
        if (!(frames & 7)) { wr16(0xA010, (uint16_t)(rd16(0xA010) - 1)); c += 8 + 16; }
        else c += 10;
        wr16(0xA012, rd16(0xA010));
        c += 20;
    }
    c += 12;
    if (!rd16(0xA014)) {
        wr16(0xA016, 0);
        cpu_charge_insn(c + 8 + 16 + 16);
        return;
    }
    if (frames & 2) {
        wr16(0xA016, 0);
        cpu_charge_insn(c + 10 + 10 + 10 + 16 + 16);
        return;
    }
    c += 10 + 10 + 8 + 4 + 8;
    if (!(frames & 7)) { wr16(0xA014, (uint16_t)(rd16(0xA014) - 1)); c += 8 + 16; }
    else c += 10;
    wr16(0xA016, rd16(0xA014));
    cpu_charge_insn(c + 20 + 16);
}

/* $01CE26. The stages' times cleared, $C0 words from SPLIT_TIMES set to $FFFF. */
void ClearStageTimes(void)
{
    for (uint16_t a = SPLIT_TIMES; a < SPLIT_TIMES + 0x180; a += 2) wr16(a, 0xFFFF);
}

/* $01CE3A. The stage's starting time into v_timer. */
void StageTime(void)
{
    wr16(v_timer, rom16(STAGE_TIMES + (uint32_t)(int16_t)rd16(v_stage)));
}

/* (the code at $01CDB8, in NewGame's and StageTimeReset's routines) The palette black, the
 * message mode 4. */
void PaletteBlack(void)
{
    for (uint16_t a = v_palette; a < v_palette + 0x100; a += 4) wr32(a, 0);
    wr16(0xFF2A, 4);
}

/* $01CDB4. A stage's time, the palette black. */
void StageTimeReset(void)
{
    StageTime();
    PaletteBlack();
}

/* $01CCF4. A new game, the first stage, the shot mode 2, the health $200 of $200, the score 0,
 * three credits, the counts and the stages' times cleared, the palette black. */
void NewGame(void)
{
    wr16(v_stage, 0);
    wr16(0xA22A, 2);
    wr8(0xA209, 0);
    wr16(v_health, 0x200);
    wr16(v_healthMax, 0x200);
    wr32(v_score, 0);
    wr16(0x822A, 0);
    wr16(v_credits, 3);
    wr16(0xFF40, 0);
    wr16(0xFF42, 0);
    wr16(0xFF44, 0);
    wr16(v_slowdown, 0);
    wr16(v_scrollLayout, 0);
    wr8(0xFF31, 0);
    ClearStageTimes();
    PaletteBlack();
}

/* $01CDF4. The time when the stage's message came, into SPLIT_TIMES. */
void SaveSplitTime(void)
{
    wr16((uint16_t)(SPLIT_TIMES + rd16(v_stage)), rd16(v_timer));
}

/* $01CE04. The time at the stage's end, into CLEAR_TIMES. */
void SaveClearTime(void)
{
    wr16((uint16_t)(CLEAR_TIMES + rd16(v_stage)), rd16(v_timer));
}

/* $01CE14. The stage's results seen once more (up to 999). */
void CountVisit(void)
{
    uint16_t a = (uint16_t)(VISITS + rd16(v_stage));
    if ((int16_t)(rd16(a) - 0x3E7) < 0) wr16(a, (uint16_t)(rd16(a) + 1));
}

/* (the code at $01CD3A, in NewGame's routine) A stage started again, the health full, the
 * weapons' ammunition (all $3E8 unless the difficulty is 0), the score and the counts cleared,
 * the stage's time, the palette black, the message $50 with the stage's delay. */
void StageReset(void)
{
    wr16(v_health, rd16(v_healthMax));
    if (rd16(v_difficulty)) {
        uint16_t full = 0x3E8;
        wr16(0xA268, full);
        wr16(0xA26A, full);
        wr16(0xA26C, full);
        wr16(0xA26E, full);
    }
    wr16(0xA260, rd16(0xA268));
    wr16(0xA262, rd16(0xA26A));
    wr16(0xA264, rd16(0xA26C));
    wr16(0xA266, rd16(0xA26E));
    wr32(v_score, 0);
    wr16(0x822A, 0);
    wr16(0xFF42, 0);
    wr16(0xFF44, 0);
    wr16(v_slowdown, 0);
    wr16(0xA21C, 0);
    wr16(v_scrollLayout, 0);
    wr8(0xFF31, 0);
    StageTimeReset();
    wr16(0x80C2, 0x50);
    uint16_t s = rd16(v_stage);
    uint16_t i = (uint16_t)((s & 0xFF00) | (uint8_t)((int8_t)s >> 1));
    wr8(0x80C8, rom8(0x01CDCE + (uint32_t)(int16_t)i));
}

/* $01DFB6. Mode $3C, the stage's ready screen, the display off, the font, the plane's tiles,
 * the palette, the display on, mode $40 for $40 frames. */
void ReadyInit(void)
{
    clr8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0);
    ScreenReset();
    LoadGameTilesD400();
    LoadStageGraphics();
    RunCommands(0x01E012);
    wr16(v_mode, (uint16_t)(rd16(v_mode) + 4));
    wr16(v_modeState, 0x40);
    LoadGameTilesD400();
    uint32_t copy;
    LoadColours(0x00BAD2, &copy);
    wr8((uint16_t)(v_vdpRegs + 0x25), 0);
    set8((uint16_t)(v_vdpRegs + 3), 6);
    wr8(v_displayOn, 0x80);
    PlayStageMusic();
}

/* $01E024. Mode $40, the text blinking (8 frames each way) while the state counts down, then
 * the stage's entry (mode $0C), the stage started again. */
void Ready(void)
{
    uint16_t n = (uint16_t)(rd16(v_modeState) - 1);
    if ((int16_t)n < 0) {
        wr16(v_mode, 0xC);
        wr16(v_modeState, 0);
        StageReset();
        return;
    }
    wr16(v_modeState, n);
    if (n & 8) DrawText(0xC6A0, 0x46A0, 0x004671);
    else DrawText(0xC6A0, 0x46A0, 0x004660);
}
