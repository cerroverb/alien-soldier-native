/* The rest of the stages' flow B (v_stageGroup 4, stages 13 to 16, its first states are in
 * stages_flow.c), stage 13's two bosses and the transition into stage 12 (never run), stage
 * 14's wait for its bosses with the twinkling stars tile, stage 15's rise to its boss, stage
 * 16's climb, its flash and the descent. The states that never ran in the recorded runs are
 * ported from the listing. Alien Soldier's own code. */
#include "game.h"

#define STAGE_SIGNAL  0xA958u            /* byte, bit 0 set when a boss is done */
#define STAR_PHASES   0xA3E0u            /* 4 longs, the stars tile's four pattern phases */
#define STAR_STEPS    0x00E3CCu          /* 4 longs, added to the phases a frame */
#define STAR_PATTERNS 0x00E3ECu          /* 8 x 8 bytes, the patterns, two a byte column */
#define STARS_VRAM    0x1BC0u            /* the stars tile in VRAM */
#define WAIT_FRAMES   0x806Eu            /* word, a wait's frames (CountDown806E) */
#define FLASH_COUNT   0x806Cu            /* word, a counter (stage 12's entry), long, the camera's x kept while a row is drawn */
#define FLASH_LEVEL   0x8068u            /* long, a speed (stage 12's entry), word, a wait, then the flash's frames */
#define FLASH_TINT    0x806Au            /* word, the flash's tint, then its colours' index */
#define RISE_SPEED    0x8064u            /* long, stage 16's rise (16.16) */
#define DESCENT_COUNT 0x8128u            /* word, the descent's count */
#define DESCENT_POS   0x812Cu            /* long, the descent's position (16.16) */
#define DESCENT_SPEED 0x8130u            /* long, its speed */
#define SPRITE_Y      0xEC00u            /* the sprites' y words the stage's objects read */
#define STAGE_MUSIC   0xA230u            /* the stage's music, 0 for none */
#define GAME_FLAG     0xA209u            /* byte, bit 0 set by the game over screen */
#define CUT_VARIANT   0xA29Cu            /* word, the cutscene's variant (frontend_cutscene.c) */
#define TRANSITION    0xC620u            /* the transition's record (BeginTransition) */
#define PLAYER        0xA400u
#define PLANE_A       0x011326u

static void next_step(void) { wr16(v_stageStep, (uint16_t)(rd16(v_stageStep) + 2)); }

/* $00E3C0. The next star pattern's phase, the long at *phase on by the step at *step, its high
 * word returned (the pattern's first row), *phase and *step moved on. */
uint16_t StarsPhase(uint16_t *phase, uint32_t *step)
{
    uint32_t d0 = rd32(*phase) + rom32(*step);
    *step += 4;
    wr32(*phase, d0);
    *phase += 4;
    return (uint16_t)(d0 >> 16);
}

/* $00E34E. The stars tile, four byte columns of 8 rows into the tile staged at v_tileStage,
 * each a pattern's bytes from its phase (wrapping in 8) or'd with a second pattern's, the tile
 * queued to VRAM $1BC0, the stage on by $20. */
void StarsTile(void)
{
    uint16_t phase = STAR_PHASES;
    uint32_t step = STAR_STEPS, pattern = STAR_PATTERNS;
    uint16_t at = rd16(v_tileStage);
    /* charged by instruction (the 68000's times), paid before each call, the start 48, a column's
     * bsr.w 18, 8 rows of 48 (andi.w, move.b (d8,a2,d0.w),(a4) 18, addq.w twice, dbf), adda.l #
     * 16, suba.w # 12, bsr.w, 8 rows of 60 (move.b (a4), or.b, move.b to (a4)), adda.l, suba.w,
     * dbf, the end's move.w #, move.l #, jsr abs.l 20, then addi.w #,abs.w 20, rts. The fit was
     * 4086, all but 66 of it after the calls. */
    uint32_t c = 8 + 8 + 4 + 8 + 4 + 12 + 4;
    for (int col = 3; col >= 0; col--) {
        cpu_charge_insn(c + 18);
        uint16_t d0 = StarsPhase(&phase, &step);
        for (int row = 7; row >= 0; row--) {
            d0 &= 7;
            wr8(at, rom8(pattern + d0));
            d0++;
            at += 4;
        }
        pattern += 8;
        at -= 0x20;
        cpu_charge_insn(8 * 48 + 4 + 16 + 12 + 18);
        d0 = StarsPhase(&phase, &step);
        for (int row = 7; row >= 0; row--) {
            d0 &= 7;
            wr8(at, rd8(at) | rom8(pattern + d0));
            d0++;
            at += 4;
        }
        pattern += 8;
        at -= 0x1F;
        c = 8 * 60 + 4 + 16 + 12 + (col ? 10 : 14);
    }
    cpu_charge_insn(c + 8 + 12 + 20);
    QueueTileStage(STARS_VRAM, 0x94009310u);
    wr16(v_tileStage, (uint16_t)(rd16(v_tileStage) + 0x20));
    cpu_charge_insn(20 + 16);
}

/* $00DCEE. The stars tile, plane B's x on by the speed at $FF8068. Never ran, from the
 * listing. */
void StarsDrift(void)
{
    StarsTile();
    wr32(v_camBX, rd32(v_camBX) + rd32(FLASH_LEVEL));
}

/* ---- stage 13 ---- */

/* $00DA34. Step 8, the next stage once the timer is out, the camera following, plane B by its
 * move. Never ran, from the listing. */
void FlowB08(uint16_t obj)
{
    AdvanceStage();
    CameraFollowX(obj);
    ParallaxDelta();
}

/* $00DAA4. Step $12, the next stage once the timer is out, then as FlowB10 without its
 * preload. Never ran, from the listing. */
void FlowB12(uint16_t obj)
{
    AdvanceStage();
    if (!rd16(0xA968)) {
        CameraFollowX(obj);
        ParallaxDelta();
        return;
    }
    CameraDrift();
    ParallaxDelta();
    if (rd16(v_stage) == 0x14 || !rd16(0xA968)) return;
    uint16_t x = rd16(v_camX);
    x = (uint16_t)((x & 0xFF) + 0x1000 - (x & 0x100));
    wr16(v_camX, x);
    wr16(v_camLastX, x);
}

/* $00DBCE. Step $24, once the timer is out the next step, $FF820C 0, the next stage, the game
 * flag and the counter 0, sound $CA. Never ran, from the listing. */
void FlowB24(uint16_t obj)
{
    (void)obj;
    if (rd16(v_stageTimer)) return;
    next_step();
    wr16(0x820C, 0);
    wr16(v_stage, (uint16_t)(rd16(v_stage) + 2));
    wr8(GAME_FLAG, 0);
    wr16(FLASH_COUNT, 0);
    QueueSoundUnless2(0xCA);
}

/* $00DBF4. Step $26, while $FF80E6 is 0 or negative the counter up, at $3C the next step, the
 * camera at (-$320, 0), the counter $1C, the speed 12.0, plane A's scroll mode 0, every object
 * cleared, the camera's x not followed, the player's state $50, the end speed and $FF830A 0,
 * the plane filled from tile $4000, stage 12's graphics, the palette tinted to the counter (at
 * most 28). Never ran, from the listing. */
void FlowB26(uint16_t obj)
{
    (void)obj;
    if ((int16_t)rd16(0x80E6) <= 0) {
        wr16(FLASH_COUNT, (uint16_t)(rd16(FLASH_COUNT) + 1));
        if (rd16(FLASH_COUNT) == 0x3C) {
            next_step();
            wr16(v_camX, 0xFCE0);
            wr16(v_camY, 0);
            wr16(FLASH_COUNT, 0x1C);
            wr32(FLASH_LEVEL, 0xC0000u);
            wr8(v_scrollModeA, 0);
            ClearObjectsBut(0, 0);
            set8(v_cameraLock, 6);
            wr16(PLAYER + 4, 0x50);
            wr32(v_scriptEndSpeed, 0);
            wr32(0x830A, 0);
            wr16(v_rowPlane, 0x4000);
            wr16(v_rowX, 0);
            FillPlane();
            StageGraphics12();
        }
    }
    uint16_t level = rd16(FLASH_COUNT);
    if ((int16_t)(level - 0x1C) >= 0) level = 28;
    TintPalette(level);
}

/* $00DC88. Step $2A, the camera's x on 6 a frame, once it is not negative the next step, the
 * counter $60, the x 0, the camera's x followed again, the player's +$48 1, the stars drift,
 * plane A's column at x + $158 (once that is not negative) drawn at y 0. Never ran, from the
 * listing. */
void FlowB2A(uint16_t obj)
{
    (void)obj;
    wr16(v_camX, (uint16_t)(rd16(v_camX) + 6));
    if ((int16_t)rd16(v_camX) >= 0) {
        next_step();
        wr16(FLASH_COUNT, 0x60);
        wr16(v_camX, 0);
        clr8(v_cameraLock, 6);
        wr16(PLAYER + 0x48, 1);
    }
    StarsDrift();
    uint16_t x = (uint16_t)(rd16(v_camX) + 0x158);
    if ((int16_t)x < 0) return;
    DrawColumnA(x, 0);
}

/* $00DC70. Step $28, the palette tinted to the counter, the camera's x on 6, the counter
 * down, at its end the next step and step $2A's frame, else step $2A's tail. Never ran, from
 * the listing. */
void FlowB28(uint16_t obj)
{
    TintPalette(rd16(FLASH_COUNT));
    wr16(v_camX, (uint16_t)(rd16(v_camX) + 6));
    wr16(FLASH_COUNT, (uint16_t)(rd16(FLASH_COUNT) - 1));
    if ((int16_t)rd16(FLASH_COUNT) < 0) {
        next_step();
        FlowB2A(obj);
        return;
    }
    StarsDrift();
    uint16_t x = (uint16_t)(rd16(v_camX) + 0x158);
    if ((int16_t)x < 0) return;
    DrawColumnA(x, 0);
}

/* $00DD0E. Step $34, step $36, a type $298 object in slot $C620 in state 0, the H-interrupt
 * effect $30, $FF7800 cleared, then step $36's frame. */
void FlowB34(uint16_t obj)
{
    wr16(v_stageStep, 0x36);
    wr16(TRANSITION, 0x298);
    wr16(TRANSITION + 4, 0);
    wr16(v_hintEffect, 0x30);
    wr16(v_hintState, 0);
    cpu_charge_insn(16 + 16 + 16 + 16 + 16 + 20);   /* by instruction, then run into step $36 */
    ClearRam7800();
    FlowB36(obj);
}

/* $00DCC0. Step $2C, the speed down $4000 a frame to 0, the stars drift, the counter down, at
 * its end $50 frames, music $89, step $34. Never ran, from the listing. */
void FlowB2C(uint16_t obj)
{
    wr32(FLASH_LEVEL, rd32(FLASH_LEVEL) - 0x4000);
    if ((int32_t)rd32(FLASH_LEVEL) < 0) wr32(FLASH_LEVEL, 0);
    StarsDrift();
    wr16(FLASH_COUNT, (uint16_t)(rd16(FLASH_COUNT) - 1));
    if ((int16_t)rd16(FLASH_COUNT) >= 0) return;
    wr16(v_stageTimer, 0x50);
    PlayMusic(0x89);
    FlowB34(obj);
}

/* ---- stage 14, its bosses ---- */

/* $00DD2E. Step $36, the stars tile, a pixel a frame to x $3E0, then the boss's approach with
 * the boss's health and its most kept. */
void FlowB36(uint16_t obj)
{
    (void)obj;
    /* charged by instruction, paid before each call (the fit was 18 on entry, 62 on leaving) */
    cpu_charge_insn(18);
    StarsTile();
    cpu_charge_insn(18);
    ScrollStep();
    if ((int16_t)(rd16(v_camX) - 0x3E0) < 0) { cpu_charge_insn(16 + 10 + 16); return; }
    wr16(v_scratch, rd16(v_bossHealth));
    wr16(v_scratch + 2, rd16(v_bossHealthMax));
    cpu_charge_insn(16 + 12 + 20 + 20 + 18);
    BossApproach();
    wr16(v_bossHealth, rd16(v_scratch));
    wr16(v_bossHealthMax, rd16(v_scratch + 2));
    cpu_charge_insn(20 + 20 + 16);
}

/* $00DD5E. Step $38, the stars tile, a pixel a frame until past x $460, then $100 frames, the
 * next step, the camera held at $460, the H-interrupt effect 0, the rows to fill from tile
 * $6000 at x 0 (32 rows). */
void FlowB38(uint16_t obj)
{
    (void)obj;
    /* charged by instruction, paid before each call (the fit was 18 on entry, 66 on leaving) */
    cpu_charge_insn(18);
    StarsTile();
    cpu_charge_insn(18);
    ScrollStep();
    if ((int16_t)(0x460 - rd16(v_camX)) >= 0) { cpu_charge_insn(8 + 12 + 10 + 16); return; }
    /* move.w #, cmp.w, bpl.w, then move.w #,abs.w, addq.w, clr.l, move.w d0 three times,
     * clr.w twice, move.w #, clr.w, move.w #, rts */
    cpu_charge_insn(8 + 12 + 12 + 16 + 16 + 20 + 3 * 12 + 2 * 16 + 16 + 16 + 16 + 16);
    wr16(WAIT_FRAMES, 0x100);
    next_step();
    wr32(v_camDX, 0);
    wr16(v_camX, 0x460);
    wr16(v_camMinX, 0x460);
    wr16(v_camMaxX, 0x460);
    wr16(v_hintEffect, 0);
    wr16(v_hintState, 0);
    wr16(v_rowCount, 0x1F);
    wr16(v_rowX, 0);
    wr16(v_rowPlane, 0x6000);
}

/* $00DDA6. Step $3A, the stars tile, a row filled, at the last, once the wait is out or the
 * transition's record clear, the next step, the boss's health $7000, its counter $1E0, the
 * transition at $1147C. */
void FlowB3A(uint16_t obj)
{
    (void)obj;
    /* charged by instruction, paid before each call, BeginTransition is run into by bra.w (the
     * fit was 18 on entry, 46 on leaving) */
    cpu_charge_insn(18);
    StarsTile();
    cpu_charge_insn(20);
    if (!FillNextRow()) { cpu_charge_insn(10 + 16); return; }
    wr16(WAIT_FRAMES, (uint16_t)(rd16(WAIT_FRAMES) - 1));
    uint32_t c = 12 + 16;
    if ((int16_t)rd16(WAIT_FRAMES) >= 0) {
        c += 8 + 12;
        if (rd16(TRANSITION)) { cpu_charge_insn(c + 10 + 16); return; }
        c += 12;
    } else c += 10;
    cpu_charge_insn(c + 16 + 4 * 16 + 12 + 10);
    next_step();
    wr16(v_bossHealth, 0x7000);
    wr16(v_bossHealthMax, 0x7000);
    wr16(v_bossCounter, 0x1E0);
    wr16(v_bossCounterMax, 0x1E0);
    BeginTransition(0x01147Cu);
}

/* $00DDE8. Step $3C, the stars tile, once the transition's record is clear the next step and
 * the input script $22 (never ran), the camera follows. */
void FlowB3C(uint16_t obj)
{
    /* charged by instruction, paid before each call, CameraFollowX is run into by bra.w, its rts
     * this routine's (the fit was 18 on entry, 32 on leaving) */
    cpu_charge_insn(18);
    StarsTile();
    uint32_t c = 12;
    if (rd16(TRANSITION) == 0) {
        next_step();
        wr16(v_inputScript, 0x22);
        c += 8 + 16 + 16;
    } else c += 10;
    cpu_charge_insn(c + 10);
    CameraFollowX(obj);
}

/* $00DE00. Step $3E, the stars tile, the camera follows, the game not over and the script
 * done, music $92, the message at $1E587, the stage's end. Never ran, from the listing. */
void FlowB3E(uint16_t obj)
{
    /* charged by instruction, paid before each call (EndStage run into by bra.w) */
    cpu_charge_insn(18);
    StarsTile();
    cpu_charge_insn(18);
    CameraFollowX(obj);
    if (rd16(v_gameOver)) { cpu_charge_insn(12 + 10 + 16); return; }
    if (rd16(v_scriptStep)) { cpu_charge_insn(12 + 12 + 12 + 10 + 16); return; }
    cpu_charge_insn(12 + 12 + 12 + 12 + 8 + 20);
    PlayMusic(0x92);
    wr32(v_stageMessage, 0x01E587u);
    cpu_charge_insn(24 + 10);
    EndStage();
}

/* ---- stage 15 ---- */

/* $00DE4E. Step $42, the camera after the player to x $400, then the boss's approach. */
void FlowB42(uint16_t obj)
{
    ScrollRight(obj);
    if ((int16_t)(rd16(v_camX) - 0x400) < 0) return;
    BossApproach();
}

/* $00DE44. Step $40, the next step, $50 frames, then step $42's frame. */
void FlowB40(uint16_t obj)
{
    next_step();
    wr16(v_stageTimer, 0x50);
    FlowB42(obj);
}

/* $00DE60. Step $44, a pixel a frame until past x $480, then the next step, the camera held
 * at $480, the transition at $11498. */
void FlowB44(uint16_t obj)
{
    (void)obj;
    ScrollStep();
    if ((int16_t)(0x480 - rd16(v_camX)) >= 0) return;
    next_step();
    wr32(v_camDX, 0);
    wr16(v_camX, 0x480);
    wr16(v_camMinX, 0x480);
    wr16(v_camMaxX, 0x480);
    BeginTransition(0x011498u);
}

/* $00DE8E. Step $46, once the transition's record is clear the next stage preloaded (the
 * long way), plane B's camera at (0, 0). */
void FlowB46(uint16_t obj)
{
    (void)obj;
    if (rd16(TRANSITION)) return;
    PreloadNextStageLong();
    wr16(v_camBX, 0);
    wr16(v_camBY, 0);
}

/* $00DEA2. Step $48, the next stage once the timer is out, the camera following. */
void FlowB48(uint16_t obj)
{
    AdvanceStage();
    CameraFollowX(obj);
}

/* ---- stage 16 ---- */

/* $00DEAA. Step $4A, the camera after the player to x $660, then the next step, the x $660,
 * the camera's x not followed (bit 6 of $FF8245). */
void FlowB4A(uint16_t obj)
{
    ScrollRight(obj);
    if ((int16_t)(rd16(v_camX) - 0x660) < 0) return;
    next_step();
    wr16(v_camX, 0x660);
    set8(v_playerAction + 1, 6);
}

/* $00DECA. Step $4C, the camera up after the player to y $E3E8, then bit 0 of the fade's flags
 * clear, the palette level -$1C, the palette effect 6, the boss's approach. */
void FlowB4C(uint16_t obj)
{
    ScrollUp(obj);
    if ((int16_t)(rd16(v_camY) - 0xE3E8) < 0) return;
    clr8(v_fadeFlags, 0);
    wr16(v_paletteLevel, 0xFFE4);
    wr16(v_paletteEffect, 6);
    BossApproach();
}

/* $00DEEE. Step $4E, a pixel up a frame until past y $E420, then the next step, the y $E420,
 * the camera's limits $660, every object cleared, the transition at $114B4. */
void FlowB4E(uint16_t obj)
{
    (void)obj;
    ScrollStepUp();
    if ((int16_t)(0xE420 - rd16(v_camY)) >= 0) return;
    next_step();
    wr16(v_camY, 0xE420);
    wr16(v_camMinX, 0x660);
    wr16(v_camMaxX, 0x660);
    ClearObjectsBut(0, 0);
    BeginTransition(0x0114B4u);
}

/* $00DF26. Step $50, once the transition's record is clear the next stage preloaded (never
 * ran), the camera follows. */
void FlowB50(uint16_t obj)
{
    if (rd16(TRANSITION) == 0) PreloadNextStage();
    CameraFollowX(obj);
}

/* $00DF34. Step $52, the next stage once the timer is out, the camera following. Never ran
 * from the listing. */
void FlowB52(uint16_t obj)
{
    AdvanceStage();
    CameraFollowX(obj);
}

/* $00DF3C. Step $54, while the camera's y is under $E440, a pixel up a frame with the x held
 * at $660 for it, the camera following centred, then the next step and music $8B. Never ran
 * from the listing. */
void FlowB54(uint16_t obj)
{
    if ((int16_t)(rd16(v_camY) - 0xE440) < 0) {
        wr32(FLASH_COUNT, rd32(v_camX));
        wr16(v_camX, 0x660);
        ScrollStepUp();
        wr32(v_camX, rd32(FLASH_COUNT));
        CameraFollowXCentre(obj);
        return;
    }
    next_step();
    PlayMusic(0x8B);
}

/* $00DF8E. Step $58, the camera follows, centred. */
void FlowB58(uint16_t obj)
{
    CameraFollowXCentre(obj);
}

/* $00DF6C. Step $56, the next step, a type $2B8 object in slot $C620 in state 0, the rise's
 * speed and the tint 0, the camera's y not followed by objects (bit 7 of v_cameraLock), the
 * input script $2E, then step $58's frame. */
void FlowB56(uint16_t obj)
{
    next_step();
    wr16(TRANSITION, 0x2B8);
    wr16(TRANSITION + 4, 0);
    wr32(RISE_SPEED, 0);
    wr16(FLASH_TINT, 0);
    wr8(v_cameraLock, 0x80);
    wr16(v_inputScript, 0x2E);
    FlowB58(obj);
}

/* $00DF92. Step $5A, the rise's speed up $C00 a frame to 5.0, the camera's y by it, plane A's
 * row drawn with the camera's x held at $660 for it, the camera follows, centred, at y $E620
 * the next step. */
void FlowB5A(uint16_t obj)
{
    if ((int16_t)(rd16(RISE_SPEED) - 5) < 0) wr32(RISE_SPEED, rd32(RISE_SPEED) + 0xC00);
    wr32(v_camY, rd32(v_camY) + rd32(RISE_SPEED));
    wr32(FLASH_COUNT, rd32(v_camX));
    wr16(v_camX, 0x660);
    DrawRowA();
    wr32(v_camX, rd32(FLASH_COUNT));
    CameraFollowXCentre(obj);
    if ((int16_t)(rd16(v_camY) - 0xE620) < 0) return;
    next_step();
}

/* $00DFD2. Step $5C, the camera's y by the rise's speed, the camera follows, centred. */
void FlowB5C(uint16_t obj)
{
    wr32(v_camY, rd32(v_camY) + rd32(RISE_SPEED));
    CameraFollowXCentre(obj);
}

/* $00DFDE. Step $5E, bit 1 of the fade's flags, the camera's y by the rise's speed, the
 * palette timer 5, the tint down 1 a frame to -$E, where with the camera's x at $660 the next
 * step, the limits $660, the colours at $C4A4, the 15 colours at $E322 ($E000) tinted, the
 * camera's x fraction 0 and its x a pixel toward $660 (only ever from the left). */
void FlowB5E(uint16_t obj)
{
    (void)obj;
    set8(v_fadeFlags, 1);
    wr32(v_camY, rd32(v_camY) + rd32(RISE_SPEED));
    wr16(v_paletteTimer, 5);
    wr16(FLASH_TINT, (uint16_t)(rd16(FLASH_TINT) - 1));
    if ((int16_t)(rd16(FLASH_TINT) - 0xFFF2) < 0) {
        wr16(FLASH_TINT, 0xFFF2);
        if (rd16(v_camX) == 0x660) {
            next_step();
            wr16(v_camMinX, 0x660);
            wr16(v_camMaxX, 0x660);
            uint32_t copy;
            LoadColours(0x00C4A4u, &copy);
        }
    }
    TintColours(rd16(FLASH_TINT), 14, 0xE000, 0xE322);
    wr16(v_camX + 2, 0);
    if (rd16(v_camX) == 0x660) return;
    if ((int16_t)(rd16(v_camX) - 0x660) < 0) wr16(v_camX, (uint16_t)(rd16(v_camX) + 1));
    else wr16(v_camX, (uint16_t)(rd16(v_camX) - 1));   /* never ran */
}

/* $00E084. Step $62, a row of plane A, at the last the next step, the tint 0. */
void FlowB62(uint16_t obj)
{
    (void)obj;
    DrawNextRow();
    if ((int16_t)rd16(v_rowCount) >= 0) return;
    next_step();
    wr16(FLASH_TINT, 0);
}

/* $00E056. Step $60, the next step, the camera's y -$80 (its last too), $FFA914 0, plane A's
 * rows from ($1000, 0) set up (32 rows), then step $62's frame. */
void FlowB60(uint16_t obj)
{
    next_step();
    wr16(v_camY, 0xFF80);
    wr16(v_camLastY, 0xFF80);
    wr16(0xA914, 0);
    wr32(v_rowPlane, PLANE_A);
    wr16(v_rowX, 0x1000);
    wr16(v_rowY, 0);
    wr16(v_rowCount, 0x1F);
    FlowB62(obj);
}

/* $00E09A. Step $64, $14 frames at $FF8068. */
void FlowB64(uint16_t obj)
{
    (void)obj;
    wr16(FLASH_LEVEL, 0x14);
}

/* $00E110. Step $68, the camera's y down 8 a frame unless it is 0. */
void FlowB68(uint16_t obj)
{
    (void)obj;
    if (rd16(v_camY) == 0) return;
    wr16(v_camY, (uint16_t)(rd16(v_camY) + 8));
}

/* $00E0A2. Step $66, the frames down, then, the camera down 8, the colours at $E322 lit one
 * more a frame ($4000, the index at $FF806A on by 2 to $1E), each of the 12 fading by $300 a
 * frame down to its own at $E3A2 (0 stays), once all 12 match the next step and the player's
 * bucket $18. */
void FlowB66(uint16_t obj)
{
    (void)obj;
    wr16(FLASH_LEVEL, (uint16_t)(rd16(FLASH_LEVEL) - 1));
    if ((int16_t)rd16(FLASH_LEVEL) >= 0) return;
    FlowB68(obj);
    uint16_t a0 = 0xE322, a1 = 0xE3A2;
    uint16_t i = (uint16_t)(((int16_t)rd16(FLASH_TINT) >> 1) & 0x1E);
    if (i != 0x1E) {
        wr16(FLASH_TINT, (uint16_t)(rd16(FLASH_TINT) + 2));
        wr16((uint16_t)(a0 + i), 0x4000);
    }
    uint16_t matched = 0;
    for (uint16_t k = 0; k < 24; k += 2) {
        uint16_t c = rd16((uint16_t)(a0 + k));
        if (!c) continue;
        if (c == rd16((uint16_t)(a1 + k))) {
            matched++;
            continue;
        }
        c -= 0x300;
        if ((int16_t)c < 0) wr16((uint16_t)(a0 + k), rd16((uint16_t)(a1 + k)));
        else wr16((uint16_t)(a0 + k), c);
    }
    if ((int16_t)(matched - 0xC) < 0) return;
    next_step();
    wr8(PLAYER + 0x20, 0x18);
}

/* $00E11C. Step $6A, the game not over, the message at $1E4E5 and the stage's end, a fade to
 * white (mode $8002, level 0, every component), the display's flag $80, music $8B. Never ran
 * from the listing. */
void FlowB6A(uint16_t obj)
{
    (void)obj;
    if (rd16(v_gameOver)) return;
    wr32(v_stageMessage, 0x01E4E5u);
    EndStage();
    wr16(v_fadeMode, 0x8002);
    wr16(v_fadeLevel, 0);
    wr16(v_fadeComponents, 0xE000);
    wr8(0xF705, 0x80);
    wr8(STAGE_MUSIC, 0x8B);
}

/* $00E1F2. The descent (unless bit 0 of the signal is set, which never was), the camera's y
 * the count less $28, negated, the speed -1.625, the position on by it, the position / $100
 * times 4 and times 3 (their high words after a shift of 8) into the sprites' y words at $EC02
 * (4 at +0 and +$4C, 3 at +4, +8, +$C, +$40, +$44 and +$48). */
void DescentSprites(void)
{
    if (bit8(STAGE_SIGNAL, 0)) return;
    wr16(v_camY, (uint16_t)(0 - (uint16_t)(rd16(DESCENT_COUNT) - 0x28)));
    wr32(DESCENT_SPEED, 0xFFFEA000u);
    uint32_t pos = rd32(DESCENT_POS) + rd32(DESCENT_SPEED);
    wr32(DESCENT_POS, pos);
    int32_t d0 = (int32_t)pos >> 8;
    int16_t w = (int16_t)d0;
    uint16_t y4 = (uint16_t)((uint32_t)((int32_t)w * 4 << 8) >> 16);
    uint16_t y3 = (uint16_t)((uint32_t)((int32_t)w * 3 << 8) >> 16);
    wr16(SPRITE_Y + 2, y4);
    wr16(SPRITE_Y + 6, y3);
    wr16(SPRITE_Y + 0xA, y3);
    wr16(SPRITE_Y + 0xE, y3);
    wr16(SPRITE_Y + 0x42, y3);
    wr16(SPRITE_Y + 0x46, y3);
    wr16(SPRITE_Y + 0x4A, y3);
    wr16(SPRITE_Y + 0x4E, y4);
}

/* $00E1C0. Steps $6C and $6E, the count $18, the descent, while the transition's record is
 * clear the boss's approach. */
void FlowB6C(uint16_t obj)
{
    (void)obj;
    wr16(DESCENT_COUNT, 0x18);
    DescentSprites();
    if (rd16(TRANSITION)) return;
    BossApproach();
}

/* $00E1D6. Step $70, the descent, the next step, the transition at $11500. */
void FlowB70(uint16_t obj)
{
    (void)obj;
    DescentSprites();
    next_step();
    BeginTransition(0x011500u);
}

/* $00E1E8. Step $72, once the transition's record is clear the next step (never ran), the
 * descent. */
void FlowB72(uint16_t obj)
{
    (void)obj;
    if (rd16(TRANSITION) == 0) next_step();
    DescentSprites();
}

/* $00E256. Step $74, while the game is over the descent, else a fade to white (mode $8002,
 * level 0, every component), the display's flag $80, bit 2 of the fade's flags, the cutscene's
 * variant 4, the game over 4. Never ran, from the listing. */
void FlowB74(uint16_t obj)
{
    (void)obj;
    if (rd16(v_gameOver)) {
        DescentSprites();
        return;
    }
    wr16(v_fadeMode, 0x8002);
    wr16(v_fadeLevel, 0);
    wr16(v_fadeComponents, 0xE000);
    wr8(0xF705, 0x80);
    set8(v_fadeFlags, 2);
    wr16(CUT_VARIANT, 4);
    wr16(v_gameOver, 4);
}
