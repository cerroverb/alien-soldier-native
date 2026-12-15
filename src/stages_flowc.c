/* The stages' flow C (v_stageGroup 8, stages 17 to 19), the states StageFlowC runs each frame
 * from the table at $E438, the player at $FFA400 as the object (a5). Stage 17 scrolls right
 * to its bosses, stage 18's end (from step $70) drops the camera down the shaft, the planes
 * wrapping around, and climbs back out, stage 19's (from step $8A) is the scripted fly-up. The
 * states from step $28 to $44 and from $8A on never ran in the recorded runs, ported from the
 * listing. Alien Soldier's own code. */
#include "game.h"

#define STAGE_SIGNAL 0xA958u             /* byte, $80 while the stage goes on, 1 when a boss or a camera move is done (the flow's cue) */
#define FLOW_TIMER   0xA960u             /* word, a state's frames left */
#define FLOW_NARROW  0xA962u             /* word, the camera's limits closing in (8 a frame) */
#define SCROLL_SPEED 0x9610u             /* long, the wrapped scroll's speed (16.16) */
#define DROP_SPEED_A 0x9614u             /* long, plane A's camera y speed */
#define DROP_SPEED_B 0x961Cu             /* long, plane B's camera y speed */
#define WRAPPED      0x9804u             /* word, 1 once the camera wrapped around */
#define BOB_PHASE    0x8066u             /* word, the camera's bob (0 down, 2 up) */
#define STAGE_MUSIC  0xA230u             /* the stage's music, 0 for none */
#define PLANE_A      0x011326u           /* the planes' descriptors (stages_scroll.c) */
#define PLANE_B      0x011336u
#define BAND_SCROLL  0xE482u             /* plane A's scroll words by band of 16 lines, 32 bytes apart */
#define TRANSITION   0xC620u             /* the transition's record (BeginTransition) */
#define PLAYER       0xA400u

static void next_step(void) { wr16(v_stageStep, (uint16_t)(rd16(v_stageStep) + 2)); }

/* the state over, the next step once the signal is set (which is cleared) */
static int signalled(void)
{
    if (!rd8(STAGE_SIGNAL)) return 0;
    next_step();
    wr8(STAGE_SIGNAL, 0);
    return 1;
}

/* $00E67A. Plane B's x an eighth of the camera's. */
void ParallaxEighth(void)
{
    wr16(v_camBX, (uint16_t)((int16_t)rd16(v_camX) >> 3));
}

/* $00E4DE. Step 0, the camera's x not followed (bit 6 of $FF8245), the tall scroll right with
 * the parallax to x $820, then the next step. */
void FlowC00(uint16_t obj)
{
    set8(v_playerAction + 1, 6);
    ScrollRightTall(obj);
    ParallaxEighth();
    if ((int16_t)(rd16(v_camX) - 0x820) < 0) return;
    next_step();
}

/* $00E4FC. Step 2, the same to x $BF0, then the boss's approach. */
void FlowC02(uint16_t obj)
{
    ScrollRightTall(obj);
    ParallaxEighth();
    if ((int16_t)(rd16(v_camX) - 0xBF0) < 0) return;
    BossApproach();
}

/* $00E512. Step 4, the tall scroll's step with the parallax to x $C70, then the next step,
 * the camera held at $C70, the shots in front, the transition at $1151C. */
void FlowC04(uint16_t obj)
{
    (void)obj;
    ScrollStepTall();
    ParallaxEighth();
    if ((int16_t)(rd16(v_camX) - 0xC70) < 0) return;
    next_step();
    wr32(v_camDX, 0);
    wr16(v_camX, 0xC70);
    wr16(v_camMinX, 0xC70);
    wr16(v_camMaxX, 0xC70);
    wr16(v_shotPriority, 0x8000);
    BeginTransition(0x01151Cu);
}

/* $00E54E. Step 6, once the transition's record is clear the next stage preloaded (never ran),
 * the camera follows, with the parallax. */
void FlowC06(uint16_t obj)
{
    if (rd16(TRANSITION) == 0) PreloadNextStage();
    CameraFollowX(obj);
    ParallaxEighth();
}

/* $00E562. Step 8, the next stage once the timer is out, the camera following with the
 * parallax. Never ran, from the listing. */
void FlowC08(uint16_t obj)
{
    AdvanceStage();
    CameraFollowX(obj);
    ParallaxEighth();
}

/* $00E570. Step $A, the tall scroll with the parallax to x $D80, then the next step and the
 * job list at $E594. */
void FlowC0A(uint16_t obj)
{
    ScrollRightTall(obj);
    ParallaxEighth();
    if ((int16_t)(rd16(v_camX) - 0xD80) < 0) return;
    next_step();
    uint32_t list = 0x00E594u;
    NextJob(&list);
}

/* the scroll right with the parallax until the camera reaches x, whether it did */
static int scrolled_to(uint16_t obj, uint16_t x)
{
    ScrollRight(obj);
    ParallaxEighth();
    return (int16_t)(rd16(v_camX) - x) >= 0;
}

/* $00E5B6. Step $C, the scroll right to x $1120, then the next step. */
void FlowC0C(uint16_t obj)
{
    if (scrolled_to(obj, 0x1120)) next_step();
}

/* $00E5D0. Step $E, to x $1200, then the next step. */
void FlowC0E(uint16_t obj)
{
    if (scrolled_to(obj, 0x1200)) next_step();
}

/* $00E5EA. Step $10, to x $1200, then the boss's approach. */
void FlowC10(uint16_t obj)
{
    if (scrolled_to(obj, 0x1200)) BossApproach();
}

/* $00E602. Step $12, the scroll's step to x $1280, then the next step, the camera held at
 * $1280, the transition at $114E4. */
void FlowC12(uint16_t obj)
{
    (void)obj;
    ScrollStep();
    if ((int16_t)(rd16(v_camX) - 0x1280) < 0) return;
    next_step();
    wr32(v_camDX, 0);
    wr16(v_camX, 0x1280);
    wr16(v_camMinX, 0x1280);
    wr16(v_camMaxX, 0x1280);
    BeginTransition(0x0114E4u);
}

/* $00E636. Step $14, the next step on the signal, the camera follows. */
void FlowC14(uint16_t obj)
{
    if (rd8(STAGE_SIGNAL)) next_step();
    CameraFollowX(obj);
}

/* $00E644. Step $16, once the timer is out, the next step and the input script $32. */
void FlowC16(uint16_t obj)
{
    (void)obj;
    if (rd16(v_stageTimer)) return;
    next_step();
    wr16(v_inputScript, 0x32);
}

/* the stage's end once the game is not over and the script is done, the music, the message
 * at $1E4E5, EndStage */
static void end_with_message(uint8_t music)
{
    if (rd16(v_gameOver)) return;
    if (rd16(v_scriptStep)) return;
    wr8(STAGE_MUSIC, music);
    wr32(v_stageMessage, 0x01E4E5u);
    EndStage();
}

/* $00E656. Step $18, the camera follows, the stage's end with no music. */
void FlowC18(uint16_t obj)
{
    CameraFollowX(obj);
    end_with_message(0);
}

/* a boss's approach with the camera held between $40 and $80, $FF830E set, the transition at
 * `data` (the never-run steps $28 to $40) */
static void boss_in_narrow(uint32_t data)
{
    BossApproach();
    wr8(STAGE_SIGNAL, 0);
    wr16(v_camMinX, 0x40);
    wr16(v_camMaxX, 0x80);
    wr8(0x830E, 1);
    BeginTransition(data);
}

/* $00E686. Step $28, a boss's approach, the transition at $114E4. Never ran. */
void FlowC28(uint16_t obj) { (void)obj; boss_in_narrow(0x0114E4u); }

/* $00E6AC. Step $2A, the next step on the signal, the camera follows. Never ran. */
void FlowC2A(uint16_t obj)
{
    if (rd8(STAGE_SIGNAL)) next_step();
    CameraFollowX(obj);
}

/* $00E6BA. Step $2C, the stage's end, the music kept. Never ran. */
void FlowC2C(uint16_t obj)
{
    (void)obj;
    if (rd16(v_gameOver)) return;
    if (rd16(v_scriptStep)) return;
    wr32(v_stageMessage, 0x01E4E5u);
    EndStage();
}

/* $00E6D6. Step $30, a boss's approach, the transition at $115A8. Never ran. */
void FlowC30(uint16_t obj) { (void)obj; boss_in_narrow(0x0115A8u); }

/* $00E6FC. Step $32, as step $2A. Never ran. */
void FlowC32(uint16_t obj)
{
    if (rd8(STAGE_SIGNAL)) next_step();
    CameraFollowX(obj);
}

/* $00E70A. Step $34, the stage's end with music $8F. Never ran. */
void FlowC34(uint16_t obj) { (void)obj; end_with_message(0x8F); }

/* $00E72C. Step $38, a boss's approach, the transition at $115C4. Never ran. */
void FlowC38(uint16_t obj) { (void)obj; boss_in_narrow(0x0115C4u); }

/* $00E752. Step $3A, as step $2A. Never ran. */
void FlowC3A(uint16_t obj)
{
    if (rd8(STAGE_SIGNAL)) next_step();
    CameraFollowX(obj);
}

/* $00E760. Step $3C, the stage's end with music $8F. Never ran. */
void FlowC3C(uint16_t obj) { (void)obj; end_with_message(0x8F); }

/* $00E782. Step $40, a boss's approach, the transition at $115E0. Never ran. */
void FlowC40(uint16_t obj) { (void)obj; boss_in_narrow(0x0115E0u); }

/* $00E7A8. Step $42, as step $2A. Never ran. */
void FlowC42(uint16_t obj)
{
    if (rd8(STAGE_SIGNAL)) next_step();
    CameraFollowX(obj);
}

/* $00E7B6. Step $44, the stage's end with music $96. Never ran. */
void FlowC44(uint16_t obj) { (void)obj; end_with_message(0x96); }

/* ---- stage 18's end, down the shaft and back ---- */

/* $00EFE8. The map's bytes $FF7981-$FF7983 set ($82, $90, $92) and its four rows at $FF0C80
 * filled with tile $181 (64 words each). */
void FillShaftRows(void)
{
    wr8(0x7981, 0x82);
    wr8(0x7982, 0x90);
    wr8(0x7983, 0x92);
    uint16_t a0 = 0x0C80, a1 = 0x0D00, a2 = 0x0D80, a3 = 0x0E00;
    for (int k = 63; k >= 0; k--) {
        wr16(a0, 0x181); a0 += 2;
        wr16(a1, 0x181); a1 += 2;
        wr16(a2, 0x181); a2 += 2;
        wr16(a3, 0x181); a3 += 2;
    }
}

/* $00F02C. The map's bytes $FF7981-$FF7983 cleared. */
void ClearShaftBytes(void)
{
    wr8(0x7981, 0);
    wr8(0x7982, 0);
    wr8(0x7983, 0);
}

/* $00F040. The map's byte $FF7B00 2 and its row at $FF0B00 filled with tile $300. */
void FillShaftTop(void)
{
    wr8(0x7B00, 2);
    for (uint16_t k = 0; k < 0x80; k += 2) wr16((uint16_t)(0x0B00 + k), 0x300);
}

/* $00F05C. The map's byte $FF7B00 cleared. Never ran, from the listing. */
void ClearShaftTop(void)
{
    wr8(0x7B00, 0);
}

/* $00E7D8. Step $70, the next step, the signal cleared, $50 frames, bit 1 of the fade's flags,
 * the input script $36, the shaft's rows, the camera at x $6A0 (its limits and last x too), a
 * type $428 object in slot $DC40 in state 2, register $B 2, the scroll modes 4 and 3. */
void FlowC70(uint16_t obj)
{
    (void)obj;
    next_step();
    wr8(STAGE_SIGNAL, 0);
    wr16(v_stageTimer, 0x50);
    set8(v_fadeFlags, 1);
    wr16(v_inputScript, 0x36);
    FillShaftRows();
    wr16(v_camX, 0x6A0);
    wr16(v_camMinX, rd16(v_camX));
    wr16(v_camMaxX, rd16(v_camX));
    wr16(v_camLastX, rd16(v_camX));
    wr16(0xDC40, 0x428);
    wr16(0xDC44, 2);
    wr8((uint16_t)(v_vdpRegs + 0x17), 2);
    wr8(v_scrollModeA, 4);
    wr8(v_scrollModeB, 3);
}

/* ($00EC06, inside FlowC72's routine) Plane A's scroll words by band, 7 bands of half the
 * camera's x (negated), 8 of a quarter, 9 of half. */
static void shaft_bands(void)
{
    uint16_t d0 = (uint16_t)((int16_t)(uint16_t)(0 - rd16(v_camX)) >> 1);
    uint16_t d1 = (uint16_t)((int16_t)d0 >> 1);
    uint16_t a0 = BAND_SCROLL;
    for (int k = 6; k >= 0; k--, a0 += 0x20) wr16(a0, d0);
    for (int k = 7; k >= 0; k--, a0 += 0x20) wr16(a0, d1);
    for (int k = 8; k >= 0; k--, a0 += 0x20) wr16(a0, d0);
}

/* ($00EBBE, inside FlowC76's routine) After the camera's x moved by `dx`, wrapped to $800
 * when it went negative (WRAPPED set), the column 16 left of it drawn on plane A and, $C00 up,
 * on the map, then the bands. */
static void shaft_wrap_draw(uint32_t moved)
{
    if ((int32_t)moved < 0) {
        wr16(v_camX, (uint16_t)(rd16(v_camX) + 0x800));
        wr16(v_camLastX, (uint16_t)(rd16(v_camLastX) + 0x800));
        wr16(WRAPPED, 1);
    }
    uint16_t x = (uint16_t)(rd16(v_camX) - 0x10);
    if ((int16_t)x < 0) x += 0x800;
    DrawColumnA(x, rd16(v_camY));
    x = (uint16_t)(rd16(v_camX) - 0x10);
    if ((int16_t)x < 0) x += 0x800;
    DrawColumnMap(x, (uint16_t)(rd16(v_camY) - 0xC00));
    shaft_bands();
}

/* ($00EB9E, inside FlowC74's routine) The wrapped scroll left, its speed up $200 a frame to
 * 2.0, the camera's x less it (16.16), the wrap and the columns. */
static void shaft_scroll(void)
{
    wr32(SCROLL_SPEED, rd32(SCROLL_SPEED) + 0x200);
    if ((int16_t)(rd16(SCROLL_SPEED) - 2) >= 0) wr32(SCROLL_SPEED, 0x20000);
    uint32_t moved = rd32(v_camX) - rd32(SCROLL_SPEED);
    wr32(v_camX, moved);
    shaft_wrap_draw(moved);
}

/* $00E830. Step $72, the next step on the signal (cleared), the camera follows, the bands. */
void FlowC72(uint16_t obj)
{
    /* charged by instruction (the 68000's times), paid before the call, then bra.w, the bands
     * (loc_EC06, 52, 7, 8 and 9 words 16 each with the moveq's and dbf's) and rts */
    cpu_charge_insn(signalled() ? 12 + 8 + 16 + 16 + 18 : 12 + 10 + 18);
    CameraFollowX(obj);
    cpu_charge_insn(10 + 52 + 7 * 16 + 6 * 10 + 14 + 4 + 8 * 16 + 7 * 10 + 14 + 4 + 9 * 16 + 8 * 10 + 14 + 16);
    shaft_bands();
}

/* $00E846. Step $74, the next step on the signal (cleared), the wrapped scroll left. */
void FlowC74(uint16_t obj)
{
    (void)obj;
    signalled();
    shaft_scroll();
}

/* $00E858. Step $76, the scroll's speed down $1400 a frame, the next step at 0 (the speed 0),
 * the camera's x less it, the wrap and the columns. */
void FlowC76(uint16_t obj)
{
    (void)obj;
    wr32(SCROLL_SPEED, rd32(SCROLL_SPEED) - 0x1400);
    if ((int32_t)rd32(SCROLL_SPEED) < 0) {
        next_step();
        wr32(SCROLL_SPEED, 0);
    }
    uint32_t moved = rd32(v_camX) - rd32(SCROLL_SPEED);
    wr32(v_camX, moved);
    shaft_wrap_draw(moved);
}

/* $00E876. Step $78, on the signal (cleared) the next step, the drop speeds 0, the shaft's
 * bytes cleared. */
void FlowC78(uint16_t obj)
{
    (void)obj;
    if (!rd8(STAGE_SIGNAL)) return;
    next_step();
    wr8(STAGE_SIGNAL, 0);
    wr32(DROP_SPEED_A, 0);
    wr32(DROP_SPEED_B, 0);
    ClearShaftBytes();
}

/* $00EC38. The camera drops, plane A's speed down $2000 a frame to -7.5, the camera's y by it,
 * under $F600 the signal (never reached), the row of plane A $60 left of the camera (wrapped)
 * and $F8 above drawn. */
void ShaftDropA(void)
{
    uint32_t d0 = rd32(DROP_SPEED_A) - 0x2000;
    if ((int32_t)(d0 - 0xFFF88000u) < 0) d0 = 0xFFF88000u;
    wr32(DROP_SPEED_A, d0);
    wr32(v_camY, rd32(v_camY) + d0);
    if ((int16_t)(rd16(v_camY) - 0xF600) < 0) wr8(STAGE_SIGNAL, 1);
    uint16_t x = (uint16_t)(rd16(v_camX) - 0x60);
    if ((int16_t)x < 0) x += 0x800;
    DrawRow(x, (uint16_t)(rd16(v_camY) - 0xF8), PLANE_A);
}

/* $00ECAA. Plane B's camera drops, its speed down $1000 a frame to -7.5, its y by it. */
void ShaftDropB(void)
{
    uint32_t d0 = rd32(DROP_SPEED_B) - 0x1000;
    if ((int32_t)(d0 - 0xFFF88000u) < 0) d0 = 0xFFF88000u;
    wr32(DROP_SPEED_B, d0);
    wr32(v_camBY, rd32(v_camBY) + d0);
}

/* $00EC86. Plane B drops (ShaftDropB), under y $F400 the signal, its row at x 0, $F8 above,
 * drawn. */
void ShaftDropRowB(void)
{
    ShaftDropB();
    if ((int16_t)(rd16(v_camBY) - 0xF400) < 0) wr8(STAGE_SIGNAL, 1);
    DrawRow(0, (uint16_t)(rd16(v_camBY) - 0xF8), PLANE_B);
}

/* $00E892. Step $7A, both planes drop, the next step on the signal (cleared). */
void FlowC7A(uint16_t obj)
{
    (void)obj;
    ShaftDropA();
    ShaftDropRowB();
    signalled();
}

/* ($00F0B4, inside FlowC7C's routine) Plane B's x drifts by the script's end speed, with bit
 * 3 of the player's +$E set up $2000 a frame to 4.0, else down $1000 to 0, plane B's x on by
 * twice it. */
static void drift_b(void)
{
    if (!bit8(PLAYER + 0xE, 3)) {
        wr32(v_scriptEndSpeed, rd32(v_scriptEndSpeed) - 0x1000);
        if ((int32_t)rd32(v_scriptEndSpeed) < 0) wr32(v_scriptEndSpeed, 0);
    } else {
        wr32(v_scriptEndSpeed, rd32(v_scriptEndSpeed) + 0x2000);
        if ((int16_t)(rd16(v_scriptEndSpeed) - 4) >= 0) wr32(v_scriptEndSpeed, 0x40000);
    }
    wr32(v_camBX, rd32(v_camBX) + (rd32(v_scriptEndSpeed) << 1));
}

/* $00E8AA. Step $7C, plane B drops with its row, the next step on the signal (cleared), plane
 * B drifts. */
void FlowC7C(uint16_t obj)
{
    (void)obj;
    ShaftDropRowB();
    signalled();
    drift_b();
}

/* ($00EE62, inside FlowC7E's routine) The climb's set-up, the shaft's top, the camera's x not
 * followed, the camera at ($60, $E300) with its last position, plane B's at (0, $E400), the
 * camera's limits $60, the job list at $EEA6. */
static void climb_setup(void)
{
    FillShaftTop();
    set8(v_playerAction + 1, 6);
    wr16(v_camX, 0x60);
    wr16(v_camLastX, 0x60);
    wr16(v_camY, 0xE300);
    wr16(v_camLastY, 0xE300);
    wr16(v_camBX, 0);
    wr16(v_camBY, 0xE400);
    wr16(v_camMinX, rd16(v_camX));
    wr16(v_camMaxX, rd16(v_camX));
    uint32_t list = 0x00EEA6u;
    NextJob(&list);
}

/* $00E8C0. Step $7E, on the signal the next step, $20 frames and the climb's set-up, else
 * plane B drops and drifts. */
void FlowC7E(uint16_t obj)
{
    (void)obj;
    if (rd8(STAGE_SIGNAL)) {
        next_step();
        wr16(FLOW_TIMER, 0x20);
        climb_setup();
        return;
    }
    ShaftDropB();
    drift_b();
}

/* $00EED8. Once no job runs, the map buffer's tiles at $FF4020 (72 rows) offset by $F8 and
 * those at $FF4920 (2 rows) rebased to $A000 plus $F8, the rows of plane B from ($200, $E400)
 * set up for DrawNextRow (32 rows). */
void ShaftTilesB(void)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    OffsetTiles(0x4020, 0, 0xF8, 71);
    OffsetTiles(0x4920, 0xA000, 0xF8, 1);
    wr32(v_rowPlane, PLANE_B);
    wr16(v_rowX, 0x200);
    wr16(v_rowY, 0xE400);
    wr16(v_rowCount, 0x1F);
}

/* $00F08C. The script's end speed brought to 0 by $800 a frame, from either side (from below
 * never ran). */
void EndSpeedToZero(void)
{
    int32_t v = (int32_t)rd32(v_scriptEndSpeed);
    if (v == 0) return;
    if (v < 0) {
        wr32(v_scriptEndSpeed, rd32(v_scriptEndSpeed) + 0x800);
        if ((int32_t)rd32(v_scriptEndSpeed) < 0) return;
        wr32(v_scriptEndSpeed, 0);
        return;
    }
    wr32(v_scriptEndSpeed, rd32(v_scriptEndSpeed) - 0x800);
    if ((int32_t)rd32(v_scriptEndSpeed) >= 0) return;
    wr32(v_scriptEndSpeed, 0);
}

/* $00E8DC. Step $80, plane B's tiles once the jobs are done, the end speed to 0, the timer
 * down, then once no job runs the next step and the end speed 0. */
void FlowC80(uint16_t obj)
{
    (void)obj;
    ShaftTilesB();
    EndSpeedToZero();
    wr16(FLOW_TIMER, (uint16_t)(rd16(FLOW_TIMER) - 1));
    if ((int16_t)rd16(FLOW_TIMER) >= 0) return;
    if ((int16_t)rd16(v_jobKind) < 0) return;
    next_step();
    wr32(v_scriptEndSpeed, 0);
}

/* $00EF28. A row of plane B drawn (DrawNextRow), at the last, plane A's rows from (0, $E400)
 * set up (32 rows) and N returned. */
int ShaftRowsB(void)
{
    if (!DrawNextRow()) return 0;
    wr32(v_rowPlane, PLANE_A);
    wr16(v_rowX, 0);
    wr16(v_rowY, 0xE400);
    wr16(v_rowCount, 0x1F);
    return 1;
}

/* $00E8FA. Step $82, plane B's rows, at the last the next step, the signal cleared. */
void FlowC82(uint16_t obj)
{
    (void)obj;
    if (!ShaftRowsB()) return;
    next_step();
    wr8(STAGE_SIGNAL, 0);
}

/* $00E90A. Step $84, the next step on the signal. */
void FlowC84(uint16_t obj)
{
    (void)obj;
    if (rd8(STAGE_SIGNAL)) next_step();
}

/* $00ECCC. The camera rises 6 a frame to y $E200, plane A's row at (0, y + $100) drawn. */
void ShaftRise(void)
{
    wr16(v_camY, (uint16_t)(rd16(v_camY) - 6));
    if ((int16_t)(rd16(v_camY) - 0xE200) < 0) wr16(v_camY, 0xE200);
    DrawRow(0, (uint16_t)(rd16(v_camY) + 0x100), PLANE_A);
}

/* $00E916. Step $86, the rise, at y $E200 the next step, the signal and the bob cleared. */
void FlowC86(uint16_t obj)
{
    (void)obj;
    ShaftRise();
    if (rd16(v_camY) != 0xE200) return;
    next_step();
    wr8(STAGE_SIGNAL, 0);
    wr16(BOB_PHASE, 0);
}

/* $00ECF4. The camera bobs, down $E00 a frame to $E1F8 (the phase 2), then up to $E206 (the
 * phase 0 again), a negative y when up gets $12000 first. */
void ShaftBob(void)
{
    if (rd16(BOB_PHASE) == 0) {
        wr32(v_camY, rd32(v_camY) - 0xE00);
        if ((int16_t)(rd16(v_camY) - 0xE1F8) < 0) wr16(BOB_PHASE, 2);
        return;
    }
    if ((int16_t)rd16(BOB_PHASE) < 0) wr32(v_camY, rd32(v_camY) + 0x12000);
    wr32(v_camY, rd32(v_camY) + 0xE00);
    if ((int16_t)(rd16(v_camY) - 0xE206) < 0) return;
    wr16(BOB_PHASE, 0);
}

/* $00E930. Step $88, the bob, the camera follows, on the signal the next step, $40 frames,
 * the drop speeds 0, sound $F4 (never ran). */
void FlowC88(uint16_t obj)
{
    ShaftBob();
    CameraFollowX(obj);
    if (!rd8(STAGE_SIGNAL)) return;
    next_step();
    wr16(FLOW_TIMER, 0x40);
    wr32(DROP_SPEED_A, 0);
    wr32(DROP_SPEED_B, 0);
    QueueSoundUnless2(0xF4);
}

/* ---- stage 19's end, the fly-up (never ran in the recorded runs, from the listing) ---- */

/* ($00E98A, inside FlowC8A's routine) Plane A shakes by 4 to 7 (the random number), plane B
 * by 1, the camera follows. */
static void shake_follow(uint16_t obj)
{
    wr16(v_shakeLevelA, (uint16_t)((rd16(v_random) & 3) + 4));
    wr16(v_shakeLevelB, 1);
    CameraFollowX(obj);
}

/* $00E95C. Step $8A, plane A shakes by 2, the timer down, at its end the next step, the signal
 * and plane A's speed cleared, sound $F5, the camera's y $E400 (its last too), the shake, the
 * camera follows. */
void FlowC8A(uint16_t obj)
{
    wr16(v_shakeLevelA, 2);
    wr16(FLOW_TIMER, (uint16_t)(rd16(FLOW_TIMER) - 1));
    if ((int16_t)rd16(FLOW_TIMER) >= 0) {
        CameraFollowX(obj);
        return;
    }
    next_step();
    wr8(STAGE_SIGNAL, 0);
    wr32(DROP_SPEED_A, 0);
    QueueSoundUnless2(0xF5);
    wr16(v_camY, 0xE400);
    wr16(v_camLastY, 0xE400);
    shake_follow(obj);
}

/* $00E9A2. The camera's x a pixel toward $60, its limits close in by 1 each, to $60. */
void CentreCamera60(void)
{
    uint16_t d0 = 0x60;
    if (d0 != rd16(v_camX)) {
        if ((int16_t)(d0 - rd16(v_camX)) < 0) wr16(v_camX, (uint16_t)(rd16(v_camX) - 1));
        else wr16(v_camX, (uint16_t)(rd16(v_camX) + 1));
    }
    wr16(v_camMinX, (uint16_t)(rd16(v_camMinX) + 1));
    wr16(v_camMaxX, (uint16_t)(rd16(v_camMaxX) - 1));
    if ((int16_t)(d0 - rd16(v_camMinX)) >= 0) return;
    wr16(v_camMinX, d0);
    wr16(v_camMaxX, d0);
}

/* $00ED32. The camera rises, plane A's speed up $200 a frame to 0.5, the camera's y by it, at
 * $E4C0 the signal, plane A shaken by 8, the shaft's top cleared, plane A's row at (0, y +
 * $100) drawn. */
void FlyRiseA(void)
{
    uint32_t d0 = rd32(DROP_SPEED_A) + 0x200;
    if ((int32_t)(d0 - 0x8000) >= 0) d0 = 0x8000;
    wr32(DROP_SPEED_A, d0);
    wr32(v_camY, rd32(v_camY) + d0);
    if ((int16_t)(rd16(v_camY) - 0xE4C0) >= 0) {
        wr8(STAGE_SIGNAL, 1);
        wr16(v_shakeLevelA, 8);
        ClearShaftTop();
    }
    DrawRow(0, (uint16_t)(rd16(v_camY) + 0x100), PLANE_A);
}

/* $00ED7E. The camera's y on by plane B's speed, plane A's row at (0, y - $100) drawn. */
void FlyFollowA(void)
{
    wr32(v_camY, rd32(v_camY) + rd32(DROP_SPEED_B));
    DrawRow(0, (uint16_t)(rd16(v_camY) - 0x100), PLANE_A);
}

/* $00ED9A. Plane B's camera falls, its speed down $100 a frame to -0.25, its y by it, under
 * $E340 the signal, its row at ($200, y - $100) drawn. */
void FlyDropB(void)
{
    uint32_t d0 = rd32(DROP_SPEED_B) - 0x100;
    if ((int32_t)(d0 - 0xFFFFC000u) < 0) d0 = 0xFFFFC000u;
    wr32(DROP_SPEED_B, d0);
    wr32(v_camBY, rd32(v_camBY) + d0);
    if ((int16_t)(rd16(v_camBY) - 0xE340) < 0) wr8(STAGE_SIGNAL, 1);
    DrawRow(0x200, (uint16_t)(rd16(v_camBY) - 0x100), PLANE_B);
}

/* $00EDE0. The camera's y up 7.5 a frame, at $E520 the signal, plane A's row at (0, y + $F8)
 * drawn. */
void FlyUpA(void)
{
    wr32(v_camY, rd32(v_camY) + 0x78000);
    if ((int16_t)(rd16(v_camY) - 0xE520) >= 0) wr8(STAGE_SIGNAL, 1);
    DrawRow(0, (uint16_t)(rd16(v_camY) + 0xF8), PLANE_A);
}

/* $00EE0A. Plane B's y up 7.5 a frame, at $E4F8 the signal, its row at ($200, y + $F8). */
void FlyUpB(void)
{
    wr32(v_camBY, rd32(v_camBY) + 0x78000);
    if ((int16_t)(rd16(v_camBY) - 0xE4F8) >= 0) wr8(STAGE_SIGNAL, 1);
    DrawRow(0x200, (uint16_t)(rd16(v_camBY) + 0xF8), PLANE_B);
}

/* $00EE36. The same to $E700. */
void FlyUpB2(void)
{
    wr32(v_camBY, rd32(v_camBY) + 0x78000);
    if ((int16_t)(rd16(v_camBY) - 0xE700) >= 0) wr8(STAGE_SIGNAL, 1);
    DrawRow(0x200, (uint16_t)(rd16(v_camBY) + 0xF8), PLANE_B);
}

/* $00E9D0. Step $8C, the camera centred, plane B falling, the camera rising, on the signal
 * (cleared) the next step, sound $F6, the player at ($D0, $188), the transition's state on 2,
 * the shake, the camera follows. */
void FlowC8C(uint16_t obj)
{
    CentreCamera60();
    FlyDropB();
    FlyRiseA();
    if (rd8(STAGE_SIGNAL)) {
        next_step();
        wr8(STAGE_SIGNAL, 0);
        QueueSoundUnless2(0xF6);
        wr16(PLAYER + 0x10, 0xD0);
        wr16(PLAYER + 0x14, 0x188);
        wr16(TRANSITION + 4, (uint16_t)(rd16(TRANSITION + 4) + 2));
    }
    shake_follow(obj);
}

/* $00EA06. Step $8E, the camera centred, plane B falling, the camera after it, on the signal
 * the next step and $40 frames, the shake, the camera follows. */
void FlowC8E(uint16_t obj)
{
    CentreCamera60();
    FlyDropB();
    FlyFollowA();
    if (rd8(STAGE_SIGNAL)) {
        next_step();
        wr16(FLOW_TIMER, 0x40);
    }
    shake_follow(obj);
}

/* $00EA24. Step $90, the timer down, at its end the next step, the signal cleared, plane A
 * shakes by 2, the camera follows. */
void FlowC90(uint16_t obj)
{
    wr16(FLOW_TIMER, (uint16_t)(rd16(FLOW_TIMER) - 1));
    if ((int16_t)rd16(FLOW_TIMER) < 0) {
        next_step();
        wr8(STAGE_SIGNAL, 0);
    }
    wr16(v_shakeLevelA, 2);
    CameraFollowX(obj);
}

/* $00EA3C. Step $92, the camera follows, on the signal (cleared) the next step, the limits'
 * closing $40, plane B's x 0, the map buffer's tiles at $FF2020 (127 rows) rebased to $A000,
 * the shots in front. */
void FlowC92(uint16_t obj)
{
    CameraFollowX(obj);
    if (!rd8(STAGE_SIGNAL)) return;
    next_step();
    wr8(STAGE_SIGNAL, 0);
    wr16(FLOW_NARROW, 0x40);
    wr16(v_camBX, 0);
    OffsetTiles(0x2020, 0xA000, 0, 126);
    wr16(v_shotPriority, 0x8000);
}

/* $00EA8C. The camera's limits close in by 8 a frame while the closing lasts, the camera
 * follows. */
void NarrowFollow(uint16_t obj)
{
    if (rd16(FLOW_NARROW)) {
        wr16(FLOW_NARROW, (uint16_t)(rd16(FLOW_NARROW) - 8));
        wr16(v_camMinX, (uint16_t)(rd16(v_camMinX) + 8));
        wr16(v_camMaxX, (uint16_t)(rd16(v_camMaxX) - 8));
    }
    CameraFollowX(obj);
}

/* $00EA76. Step $94, both planes up, on the signal (cleared) the next step, the limits close,
 * the camera follows. */
void FlowC94(uint16_t obj)
{
    FlyUpB();
    FlyUpA();
    signalled();
    NarrowFollow(obj);
}

/* $00EAA4. Step $96, plane B up, on the signal (cleared) the next step, the limits close. */
void FlowC96(uint16_t obj)
{
    FlyUpB();
    signalled();
    NarrowFollow(obj);
}

/* $00EF7A. The palettes at $B9C0, the job list at $EF92. */
void FlyPaletteJobs(void)
{
    PaletteFromList(0x00B9C0u);
    uint32_t list = 0x00EF92u;
    NextJob(&list);
}

/* $00EABA. Step $98, plane B's y up 7.5, the limits close, on the signal (cleared) the next
 * step and the palettes and jobs. */
void FlowC98(uint16_t obj)
{
    wr32(v_camBY, rd32(v_camBY) + 0x78000);
    NarrowFollow(obj);
    if (!signalled()) return;
    FlyPaletteJobs();
}

/* $00EFAC. Once no job runs, the map buffer's tiles at $FF4020 (127 rows) offset by $F8, plane
 * A's rows from (0, 0) set up (32 rows), N while a job runs. */
int FlyTilesA(void)
{
    if ((int16_t)rd16(v_jobKind) < 0) return 1;
    OffsetTiles(0x4020, 0, 0xF8, 126);
    wr32(v_rowPlane, PLANE_A);
    wr16(v_rowX, 0);
    wr16(v_rowY, 0);
    wr16(v_rowCount, 0x1F);
    return 0;
}

/* $00EADA. Step $9A, plane B's y up 7.5, the limits close, the tiles once the jobs are done,
 * then the next step. */
void FlowC9A(uint16_t obj)
{
    wr32(v_camBY, rd32(v_camBY) + 0x78000);
    NarrowFollow(obj);
    if (FlyTilesA()) return;
    next_step();
}

/* $00EAF2. Step $9C, plane B's y up 7.5, the limits close, a row of plane A drawn, at the
 * last the next step and the camera at (0, 0) with its last position. */
void FlowC9C(uint16_t obj)
{
    wr32(v_camBY, rd32(v_camBY) + 0x78000);
    NarrowFollow(obj);
    if (!DrawNextRow()) return;
    next_step();
    wr16(v_camX, 0);
    wr16(v_camLastX, 0);
    wr16(v_camY, 0);
    wr16(v_camLastY, 0);
}

/* $00EB1A. Step $9E, plane B's y within $200, up 7.5, at $200 wrapped into $E400 and on, the
 * next step, the signal cleared. */
void FlowC9E(uint16_t obj)
{
    (void)obj;
    wr16(v_camBY, rd16(v_camBY) & 0x1FF);
    wr32(v_camBY, rd32(v_camBY) + 0x78000);
    if ((int16_t)(rd16(v_camBY) - 0x200) < 0) return;
    wr16(v_camBY, rd16(v_camBY) & 0x1FF);
    wr16(v_camBY, (uint16_t)(rd16(v_camBY) + 0xE400));
    next_step();
    wr8(STAGE_SIGNAL, 0);
}

/* $00EB48. Step $A0, plane B up to $E700, on the signal the next step. */
void FlowCA0(uint16_t obj)
{
    (void)obj;
    FlyUpB2();
    if (rd8(STAGE_SIGNAL)) next_step();
}

/* $00EF4C. The chunks at $EF58 drawn. */
void FlyChunks(void)
{
    DrawChunks(0x00EF58u);
}

/* $00E42C. Group C's states (the table at $E438, from $E4DC, the steps with nothing to do
 * point at its rts). */
void StageFlowC(uint16_t obj)
{
    call_object(0xE4DC + (uint32_t)(int16_t)rom16(0xE438 + rd16(v_stageStep)), obj);
}
