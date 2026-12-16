/* Missiray (stage 23's boss, object type $3D0 at $C620, $0537B8-$054B83), a plane drawn on the
 * background (three pieces of chunk lists, the right way up or upside down) whose eight missile
 * launchers (type $3D4, the slots after it) rise, then fire the missiles and darts of
 * enemies_space.c in six patterns (single launchers, pairs, all eight, the turn to the other
 * edge of the screen and the picture redrawn flipped or upright) kept at $9400-$9423, while two
 * flashes (type $404) fire shots when the player is near. Its death never ran in the recorded
 * play, nor did the ship (type $410) that lifts the Valkirie out at the stage's end. Alien
 * Soldier's own code, ported instruction by instruction. */
#include "game.h"

#define SINE 0x01B514u
#define BOSS 0xC620u                /* the boss's slot, its state word at $C624 */
#define BOSS_STATE 0xC624u
#define LAUNCHER_TABLE 0x0537A8u    /* 8 words, the launchers' slots ($C680 by $60) */
#define SUBSTATE 0x9400u            /* word, a pattern's step */
#define PATTERN 0x9402u             /* word, the pattern (by 2, to $10) */
#define FLIPPED 0x9404u             /* word, 1 while the picture is upside down (the boss at the top) */
#define LINE_BASE 0x9406u           /* word, the scroll lines' centre for the body... */
#define LAUNCHER_BASE 0x9408u       /* ...and for the launchers */
#define TURN_DY 0x940Au             /* word, the turn's y speed */
#define FIRE_PAUSE 0x940Cu          /* word, frames before the flashes fire again (negative, fire) */
#define TINT_LEVEL 0x940Eu          /* word, the fade's level */
#define TINT_STEP 0x9410u           /* word, the fade's position in the cycle (by 2, to $1E) */
#define TINT_WHICH 0x9412u          /* word, the fade's colours */
#define SLOTS 0x9414u               /* 8 words, the missiles' slots */
#define SCROLL_LINES 0xEC02u        /* the scroll words the frame writes (8 bytes a launcher) */
#define EYE_COLOUR 0xE37Eu          /* palette line 3's last colour */
#define LINE3 0xE360u
#define VALKIRIE 0xDB80u            /* the Valkirie's slot at the end, its x, y at +$10, +$14 */
#define VALKIRIE_Y 0xDB94u
#define STAGE_END 0xA958u           /* byte, 1 ends the stage */
#define STATES 0x0538BAu            /* the state table, offsets from each entry */
#define PATTERNS 0x053CBAu          /* the patterns' first routines, the same way */
#define EYE_COLOURS 0x053E60u       /* 4 words */
#define TINT_CYCLE 0x054542u        /* 15 words, the fade's levels */
#define SPARK_ARTS 0x0546DEu        /* 8 longs */
#define HATCHES 0x054B3Eu           /* 5 longs, the exit ship's hatch pictures */

static uint16_t w(uint16_t obj, uint16_t off) { return rd16((uint16_t)(obj + off)); }
static void setw(uint16_t obj, uint16_t off, uint16_t v) { wr16((uint16_t)(obj + off), v); }
static void addw(uint16_t a, int16_t v) { wr16(a, (uint16_t)(rd16(a) + v)); }
static void addl(uint16_t a, uint32_t v) { wr32(a, rd32(a) + v); }
static void next_state(uint16_t obj) { addw((uint16_t)(obj + 4), 2); }
static int job_running(void) { return (int8_t)rd8(v_jobKind) < 0; }   /* tst.b v_jobKind, bmi */

/* lea table(pc,d0.w),a0, adda.w (a0),a0, jmp (a0), each entry an offset from itself */
static void jump_rel(uint32_t table, uint16_t index, uint16_t obj)
{
    uint32_t at = table + (uint32_t)(int32_t)(int16_t)index;
    call_object(at + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}

/* the launchers in turn, their slot from the first on */
#define FOR_LAUNCHERS(a0, obj) for (uint16_t a0 = (uint16_t)((obj) + 0x60), n_ = 0; n_ < 8; n_++, a0 = (uint16_t)(a0 + 0x60))

/* ---- the boss ---- */

/* $0537B8. The type's routine, once started, the flash colours, the x on screen into +$4C,
 * the death (state $1A, the flash's bit 1 and the timer stopped) when the health is gone and no
 * flash is on, the launchers' y from the boss's +$4E and their +$4C (8 below it, or above when
 * flipped), then, in every started state, the scroll lines, each launcher's distance under
 * LAUNCHER_BASE into its two words when within -$C0..$30, the body's under LINE_BASE into its
 * four when within -$E0..$30. Then the state (the table at $538BA). */
void Missiray(uint16_t obj)
{
    if (w(obj, 4)) {
        cpu_charge_insn(12 + 12 + 20);
        FlashColoursDefault();
        setw(obj, 0x4C, (uint16_t)(w(obj, 0x10) + rd16(v_camX)));
        uint32_t c = 12 + 12 + 12 + 16;
        int lines_only = 0;
        if (!bit8(v_flashFlags, 2)) {
            c += 8 + 16;
            if (bit8(v_flashFlags, 1)) {
                lines_only = 1;
                c += 10;
            } else if (c += 12 + 12, !rd16(v_bossHealth)) {    /* never ran, the death */
                wr8(v_flashFlags, 2);
                setw(obj, 4, 0x1A);
                set8(v_timerStop, 0);
                c += 8 + 16 + 16 + 20;
            } else {
                c += 10;
            }
        } else {
            c += 10;
        }
        if (!lines_only) {
            int16_t d0 = (int16_t)w(obj, 0x4E);
            d0 += rd16(FLIPPED) ? -8 : 8;
            c += rd16(FLIPPED) ? 54 : 62;
            FOR_LAUNCHERS(a0, obj) {
                wr16(O(a0, 0x14), rd16(O(a0, 0x4C)));
                wr16(O(a0, 0x14), (uint16_t)(rd16(O(a0, 0x14)) + d0));
            }
            c += 7 * 54 + 58;
        }
        c += 12 + 12 + 8 + 8;
        uint16_t a1 = SCROLL_LINES;
        uint16_t a0 = (uint16_t)(obj + 0x60);
        for (int i = 0; i < 4; i++) {
            int16_t d0 = (int16_t)(rd16(LAUNCHER_BASE) - rd16(O(a0, 0x14)));
            if (d0 >= -0xC0 && d0 <= 0x30) {
                wr16(a1, (uint16_t)d0);
                wr16(O(a1, 4), (uint16_t)d0);
                c += 44;
            } else {
                c += d0 < -0xC0 ? 10 : 26;
            }
            c += 32 + 16 + (i < 3 ? 10 : 14);
            a1 += 8;
            a0 += 0x60;
        }
        int16_t d0 = (int16_t)(rd16(LINE_BASE) - w(obj, 0x14));
        c += 12 + 12 + 8 + 8 + 8;
        if (d0 >= -0xE0 && d0 <= 0x30) {
            wr16(a1, (uint16_t)d0);
            wr16(O(a1, 4), (uint16_t)d0);
            wr16(O(a1, 8), (uint16_t)d0);
            wr16(O(a1, 0xC), (uint16_t)d0);
            c += 8 + 8 + 8 + 44;
        } else {
            c += d0 < -0xE0 ? 10 : 8 + 8 + 10;
        }
        a1 += 0x10;
        for (int i = 0; i < 4; i++) {
            d0 = (int16_t)(rd16(LAUNCHER_BASE) - rd16(O(a0, 0x14)));
            if (d0 >= -0xC0 && d0 <= 0x30) {
                wr16(a1, (uint16_t)d0);
                wr16(O(a1, 4), (uint16_t)d0);
                c += 44;
            } else {
                c += d0 < -0xC0 ? 10 : 26;
            }
            c += 32 + 16 + (i < 3 ? 10 : 14);
            a1 += 8;
            a0 += 0x60;
        }
        cpu_charge_insn(c + 12 + 12 + 12 + 8);
    } else {
        cpu_charge_insn(12 + 10 + 12 + 12 + 12 + 8);
    }
    BossStateRel(obj, STATES);
}

/* $0538E6. State 0, when no job runs, the player's box, every other object cleared, plane B's
 * scroll mode 2, the pattern's words, the 20 scroll lines at -$C0, the boss at ($120, $170)
 * with its boxes, and the eight launchers (type $3D4) along it from the two tables at $53A1A
 * (their x offsets) and $53A2A (their y offsets, +$4C). */
void MissirayInit(uint16_t obj)
{
    if (job_running()) return;
    next_state(obj);
    wr8(PLAYER_OBJ + 0x20, 4);
    ClearObjectsBut(0x3D0, 0x3E0);
    wr8(v_scrollModeB, 2);
    wr16(FLIPPED, 0);
    wr16(LINE_BASE, 0xA0);
    wr16(LAUNCHER_BASE, 0xB8);
    wr16(FIRE_PAUSE, 0x80);
    for (uint16_t a0 = SCROLL_LINES; a0 <= SCROLL_LINES + 0x4C; a0 += 4) wr16(a0, 0xFF40);
    setw(obj, 0x10, 0x120);
    setw(obj, 0x14, 0x170);
    setw(obj, 0x4E, w(obj, 0x14));
    setw(obj, 2, 0xC80);
    wr8(O(obj, 0x21), 0xD0);
    wr8(O(obj, 0x23), 0x88);
    setw(obj, 0x26, 0xC8);
    wr32(O(obj, 0x2C), 0xF40CE41Cu);
    wr32(O(obj, 0x28), 0xF010E41Cu);
    setw(obj, 0x24, 0x14);
    uint16_t d6 = 0;
    FOR_LAUNCHERS(a0, obj) {
        wr16(a0, 0x3D4);
        wr16(O(a0, 2), 0xC80);
        wr8(O(a0, 0x21), 0x80);
        wr8(O(a0, 0x23), 0x10);
        wr32(O(a0, 0x2C), 0xFE02F40Cu);
        wr32(O(a0, 0x28), 0xE818E818u);
        wr16(O(a0, 0x26), 0x64);
        wr16(O(a0, 0x14), w(obj, 0x14));
        wr16(O(a0, 0x10), (uint16_t)(w(obj, 0x10) + rom16(0x053A1Au + d6)));
        wr16(O(a0, 0x4C), rom16(0x053A2Au + d6));
        d6 += 2;
    }
}

/* $053A3A, $053A52, $053A6A. The plane's first piece, as columns, the right way up, upside
 * down, and blank (the death, never run). */
void MissirayPlaneA(void) { DrawChunksByColumn(0x053A46); }
void MissirayPlaneAFlipped(void) { DrawChunksByColumn(0x053A5E); }
void MissirayPlaneAClear(void) { DrawChunksByColumn(0x053A76); }

/* $053A90, $053AAA, $053AC4. Its second piece, as rows. */
void MissirayPlaneB(void) { DrawChunks(0x053A9C); }
void MissirayPlaneBFlipped(void) { DrawChunks(0x053AB6); }
void MissirayPlaneBClear(void) { DrawChunks(0x053AD0); }

/* $053AEC, $053B06, $053B20. Its third piece. */
void MissirayPlaneC(void) { DrawChunks(0x053AF8); }
void MissirayPlaneCFlipped(void) { DrawChunks(0x053B12); }
void MissirayPlaneCClear(void) { DrawChunks(0x053B2C); }

/* $053A82. State 2, when no job runs, the second piece. */
void MissirayState02(uint16_t obj)
{
    if (job_running()) return;
    next_state(obj);
    MissirayPlaneB();
}

/* $053ADE. State 4, the third piece. */
void MissirayState04(uint16_t obj)
{
    if (job_running()) return;
    next_state(obj);
    MissirayPlaneC();
}

/* $053B3A. State 6, a single column of the first piece (the list at $53B50). */
void MissirayState06(uint16_t obj)
{
    if (job_running()) return;
    next_state(obj);
    DrawChunksByColumn(0x053B50);
}

/* $053B5C. State 8, up a line a frame (+$4E follows), at y $178 the rest of the first piece
 * (the list at $53B7E), state $A. */
void MissirayState08(uint16_t obj)
{
    addw(O(obj, 0x14), -1);
    setw(obj, 0x4E, w(obj, 0x14));
    if ((int16_t)w(obj, 0x14) > 0x178) return;
    next_state(obj);
    DrawChunks(0x053B7E);
}

/* $053B88. State $A, up a line a frame to y $150, then four launchers to rise, one at a time. */
void MissirayState0A(uint16_t obj)
{
    addw(O(obj, 0x14), -1);
    setw(obj, 0x4E, w(obj, 0x14));
    if (w(obj, 0x14) > 0x150) return;
    setw(obj, 0x14, 0x150);
    setw(obj, 0x4A, 4);
    setw(obj, 0x48, 1);
    next_state(obj);
}

/* $053BB2. State $C, every launcher to its rising mode's next state, its target offset 0. */
void MissirayState0C(uint16_t obj)
{
    FOR_LAUNCHERS(a0, obj) {
        wr16(O(a0, 0x4E), 0);
        wr8(O(a0, 0x50), 1);
        addw(O(a0, 4), 2);
    }
    next_state(obj);
}

/* $053C40. State $E, once every launcher is idle (+$52 clear), their offsets cleared, the
 * boss's +$4E its y. */
void MissirayState0E(uint16_t obj)
{
    FOR_LAUNCHERS(a0, obj) if (rd8(O(a0, 0x52))) return;
    FOR_LAUNCHERS(a0, obj) {
        wr16(O(a0, 0x4C), 0);
        wr16(O(a0, 0x4E), 0);
    }
    setw(obj, 0x4E, w(obj, 0x14));
    next_state(obj);
}

/* $053C7A. State $10, the boss message. */
void MissirayState10(uint16_t obj)
{
    MessageStart(3);
    next_state(obj);
}

/* $053C8A. State $12, when the stage timer runs, the flash flags cleared. */
void MissirayState12(uint16_t obj)
{
    if (rd16(v_stageTimer)) return;
    wr8(v_flashFlags, 0);
    next_state(obj);
}

/* $053C9A. State $14, the first pattern's first step. */
void MissirayState14(uint16_t obj)
{
    wr16(SUBSTATE, 0);
    next_state(obj);
    wr16(PATTERN, 0);
}

/* $053CAA. State $16, the flashes' fire, then the pattern by PATTERN (the table at $53CBA
 * single launchers, pairs, all eight, the turn, the flipped picture, singles twice, the turn
 * back, the upright picture). */
void MissirayAttack(uint16_t obj)
{
    MissirayFire(obj);
    jump_rel(PATTERNS, rd16(PATTERN), obj);
}

/* $053CCC. State $18, back to state $16 with the next pattern, round after the ninth. */
void MissirayNextAttack(uint16_t obj)
{
    addw(O(obj, 4), -2);
    addw(PATTERN, 2);
    if (rd16(PATTERN) != 0x12) return;
    wr16(PATTERN, 0);
}

/* $053CE2. State $1A, the death's start (never run), no boxes, each launcher to its dying
 * mode's state 0 with a delay from the table at $53D1A, $50 frames. */
void MissirayDeathStart(uint16_t obj)
{
    wr8(O(obj, 0x21), 0);
    uint16_t d6 = 0;
    FOR_LAUNCHERS(a0, obj) {
        wr8(O(a0, 0x21), 0);
        wr16(O(a0, 4), 0);
        wr8(O(a0, 0x50), 2);
        wr16(O(a0, 0x48), rom16(0x053D1Au + d6));
        d6 += 2;
    }
    next_state(obj);
    setw(obj, 0x48, 0x50);
}

/* $053D2A. State $1C (never run), sparks, after the frames, upward at 2 a frame unless flipped
 * or turning. */
void MissirayState1C(uint16_t obj)
{
    GustheadDefeatSparks(obj);
    addw(O(obj, 0x48), -1);
    if (w(obj, 0x48)) return;
    next_state(obj);
    if (rd16(FLIPPED)) return;
    if (rd16(TURN_DY)) return;
    wr32(O(obj, 0x1C), 0xFFFE0000u);
}

/* $053D50. State $1E (never run), sparks, the fall slowed by $800 a frame, once falling at 1
 * or more, state $20 with the count cleared. */
void MissirayState1E(uint16_t obj)
{
    GustheadDefeatSparks(obj);
    addl(O(obj, 0x1C), 0x800);
    if (bit8(O(obj, 0x1C), 7)) return;
    if ((int32_t)rd32(O(obj, 0x1C)) < 0x10000) return;
    setw(obj, 0x48, 0);
    next_state(obj);
}

/* $053D7A. State $20 (never run), sparks and the tint, every fourth frame the count up, at $F
 * every other object cleared, 4 frames, state $22. */
void MissirayState20(uint16_t obj)
{
    GustheadDefeatSparks(obj);
    MissirayDeathTint(obj);
    if (bit8(v_gameFrames + 1, 0)) return;
    if (bit8(v_gameFrames + 1, 1)) return;
    addw(O(obj, 0x48), 1);
    if (w(obj, 0x48) != 0xF) return;
    ClearObjectsBut(0x3D0, 0x3E0);
    setw(obj, 0x4A, 4);
    next_state(obj);
}

/* $053DB8. The whole palette tinted by the count's even part (never run). */
void MissirayDeathTint(uint16_t obj)
{
    TintColours((uint16_t)(w(obj, 0x48) & 0xE), 0x3F, 0xE000, v_palette);
}

/* $053DD4. State $22 (never run), after the frames the first piece blanked. */
void MissirayState22(uint16_t obj)
{
    MissirayDeathTint(obj);
    addw(O(obj, 0x4A), -1);
    if (w(obj, 0x4A)) return;
    MissirayPlaneAClear();
    next_state(obj);
}

/* $053DE8. State $24 (never run), the second piece blanked. */
void MissirayState24(uint16_t obj)
{
    MissirayDeathTint(obj);
    if (job_running()) return;
    MissirayPlaneBClear();
    next_state(obj);
}

/* $053DFC. State $26 (never run), the third. */
void MissirayState26(uint16_t obj)
{
    MissirayDeathTint(obj);
    if (job_running()) return;
    MissirayPlaneCClear();
    next_state(obj);
}

/* $053E10. State $28 (never run), every fourth frame the count down to 0. */
void MissirayState28(uint16_t obj)
{
    MissirayDeathTint(obj);
    if (bit8(v_gameFrames + 1, 0)) return;
    if (bit8(v_gameFrames + 1, 1)) return;
    addw(O(obj, 0x48), -1);
    if (w(obj, 0x48)) return;
    next_state(obj);
}

/* $053E32. State $2A (never run), the object freed. */
void MissirayState2A(uint16_t obj)
{
    setw(obj, 2, 0x1000);
    wr16(obj, 0);
}

/* (loc_53E3C) A pattern over, its step cleared, state $18. */
static void attack_done(uint16_t obj)
{
    wr16(SUBSTATE, 0);
    next_state(obj);
}

/* ---- pattern 0 (and $A, $C), single missiles ---- */

/* $053E46. The step (the table at $53E74), when flipped the eye's colour cycles with the
 * frame (the table at $53E60). */
void MissirayVolleyOne(uint16_t obj)
{
    MissirayVolleyOneStep(obj);
    if (!rd16(FLIPPED)) return;
    uint16_t d0 = (uint16_t)((rd16(v_gameFrames) & 3) << 1);
    wr16(EYE_COLOUR, rom16(EYE_COLOURS + d0));
}

/* $053E68. */
void MissirayVolleyOneStep(uint16_t obj)
{
    jump_rel(0x053E74, rd16(SUBSTATE), obj);
}

/* $053E7C. Step 0, once every launcher is idle, 8 missiles (4 on the easiest setting when
 * flipped). */
void MissirayVolleyOneWait(uint16_t obj)
{
    FOR_LAUNCHERS(a0, obj) if (rd8(O(a0, 0x52))) return;
    addw(SUBSTATE, 2);
    if (!rd16(FLIPPED)) {
        setw(obj, 0x4A, 8);
        return;
    }
    if (!rd16(v_difficulty)) {    /* never ran */
        setw(obj, 0x4A, 4);
        return;
    }
    setw(obj, 0x4A, 8);
}

/* $053EBE. Step 2, a free slot (type $10) for the missile into SLOTS, none, step 6 with 8
 * frames (never ran). */
void MissirayVolleyOneSlot(uint16_t obj)
{
    uint16_t a0, type;
    if (FreeSlot28(&a0, &type)) {
        wr16(a0, 0x10);
        wr16(SLOTS, a0);
        addw(SUBSTATE, 2);
        return;
    }
    addw(SUBSTATE, 4);
    setw(obj, 0x48, 8);
}

/* $053EE0. Step 4, a random idle launcher armed with the slot, a missile ($20 frames) or, when
 * flipped, a dart ($30 frames, $60 on the easiest setting), its firing mode's state 2. */
void MissirayVolleyOneArm(uint16_t obj)
{
    uint16_t d0 = (uint16_t)((rd16(v_random) & 7) << 1);
    uint16_t a0 = rom16(LAUNCHER_TABLE + d0);
    if (rd8(O(a0, 0x52))) return;
    if (!rd16(FLIPPED)) {
        wr8(O(a0, 0x51), 0);
        wr16(O(a0, 0x48), 0);
        setw(obj, 0x48, 0x20);
    } else {
        wr8(O(a0, 0x51), 1);
        wr16(O(a0, 0x48), 0);
        if (!rd16(v_difficulty)) setw(obj, 0x48, 0x60);    /* never ran */
        else setw(obj, 0x48, 0x30);
    }
    wr8(O(a0, 0x50), 0);
    wr16(O(a0, 0x54), rd16(SLOTS));
    addw(O(a0, 4), 2);
    addw(SUBSTATE, 2);
}

/* $053F44. Step 6, the frames down, then a missile fewer, none left ends the pattern, else
 * back to step 2. */
void MissirayVolleyOneCount(uint16_t obj)
{
    addw(O(obj, 0x48), -1);
    if (w(obj, 0x48)) return;
    addw(O(obj, 0x4A), -1);
    if (!w(obj, 0x4A)) {
        attack_done(obj);
        return;
    }
    addw(SUBSTATE, -4);
}

/* ---- pattern 2, pairs ---- */

/* $053F5C. The step (the table at $53F68). */
void MissirayVolleyPairs(uint16_t obj)
{
    jump_rel(0x053F68, rd16(SUBSTATE), obj);
}

/* $053F70. Step 0, four pairs, then step 2 at once. */
void MissirayVolleyPairsStart(uint16_t obj)
{
    setw(obj, 0x4A, 3);
    addw(SUBSTATE, 2);
    MissirayVolleyPairsSlots(obj);
}

/* $053F7A. Step 2, the eight slots claimed, none (never ran) ends the pattern. */
void MissirayVolleyPairsSlots(uint16_t obj)
{
    if (!MissirayClaimSlots()) {
        addw(SUBSTATE, 2);
        return;
    }
    attack_done(obj);
}

/* $053F8C. Step 4, the pair of launchers by the count (the table at $53FF6, indices into the
 * launchers' table), when both are idle, armed with two slots, missiles standing, $40
 * frames. */
void MissirayVolleyPairsArm(uint16_t obj)
{
    uint16_t d5 = (uint16_t)(w(obj, 0x4A) << 2);
    uint16_t d0 = rom16(0x053FF6u + d5), d1 = rom16(0x053FF8u + d5);
    uint16_t a2 = rom16(LAUNCHER_TABLE + d0);
    if (rd8(O(a2, 0x52))) return;
    uint16_t a3 = rom16(LAUNCHER_TABLE + d1);
    reg_a3 = 0xFFFF0000u | a3;
    if (rd8(O(a3, 0x52))) return;
    wr8(O(a2, 0x50), 0);
    wr8(O(a2, 0x51), 0);
    wr16(O(a2, 0x48), 0);
    wr16(O(a2, 0x54), rd16((uint16_t)(SLOTS + d5)));
    addw(O(a2, 4), 2);
    wr8(O(a3, 0x50), 0);
    wr8(O(a3, 0x51), 0);
    wr16(O(a3, 0x48), 0);
    wr16(O(a3, 0x54), rd16((uint16_t)(SLOTS + 2 + d5)));
    addw(O(a3, 4), 2);
    setw(obj, 0x48, 0x40);
    addw(SUBSTATE, 2);
}

/* $054006. Step 6, the frames down, a pair fewer, under none the pattern ends, else step 4. */
void MissirayVolleyPairsCount(uint16_t obj)
{
    addw(O(obj, 0x48), -1);
    if (w(obj, 0x48)) return;
    addw(O(obj, 0x4A), -1);
    if ((int16_t)w(obj, 0x4A) < 0) {
        attack_done(obj);
        return;
    }
    addw(SUBSTATE, -2);
}

/* ---- pattern 4, all eight ---- */

/* $05401E. The step (the table at $5402A). */
void MissirayVolleyAll(uint16_t obj)
{
    jump_rel(0x05402A, rd16(SUBSTATE), obj);
}

/* $054038. Step 0, twice, then step 2 at once. */
void MissirayVolleyAllStart(uint16_t obj)
{
    setw(obj, 0x4A, 1);
    addw(SUBSTATE, 2);
    MissirayVolleyAllSlots(obj);
}

/* $054042. Step 2, the slots claimed, none (never ran), step $C. */
void MissirayVolleyAllSlots(uint16_t obj)
{
    (void)obj;
    if (!MissirayClaimSlots()) {
        addw(SUBSTATE, 2);
        return;
    }
    addw(SUBSTATE, 0xA);
}

/* $054056. Step 4, once every launcher is idle. */
void MissirayVolleyAllWait(uint16_t obj)
{
    FOR_LAUNCHERS(a0, obj) if (rd8(O(a0, 0x52))) return;
    addw(SUBSTATE, 2);
}

/* $054076. Step 6, every launcher armed with its slot, its delay from one of the four rows of
 * the table at $540C2 by the random number. */
void MissirayVolleyAllArm(uint16_t obj)
{
    uint16_t a1 = SLOTS;
    uint32_t a2 = 0x0540C2u + (uint16_t)((rd16(v_random) & 3) << 4);
    uint16_t d6 = 0;
    FOR_LAUNCHERS(a0, obj) {
        wr8(O(a0, 0x50), 0);
        wr8(O(a0, 0x51), 0);
        wr16(O(a0, 0x48), rom16(a2 + d6));
        wr16(O(a0, 0x54), rd16(a1));
        a1 += 2;
        addw(O(a0, 4), 2);
        d6 += 2;
    }
    addw(SUBSTATE, 2);
}

/* $054102. Step 8, $80 frames. */
void MissirayVolleyAllDelay(uint16_t obj)
{
    setw(obj, 0x48, 0x80);
    addw(SUBSTATE, 2);
}

/* $05410E. Step $A, the frames down. */
void MissirayVolleyAllCount(uint16_t obj)
{
    addw(O(obj, 0x48), -1);
    if (w(obj, 0x48)) return;
    addw(SUBSTATE, 2);
}

/* $05411A. Step $C, the last time ends the pattern, else step 2 again (never ran). */
void MissirayVolleyAllRepeat(uint16_t obj)
{
    addw(O(obj, 0x4A), -1);
    if (!w(obj, 0x4A)) {
        attack_done(obj);
        return;
    }
    wr16(SUBSTATE, 2);
}

/* ---- pattern 6 (and $E), the turn to the other edge ---- */

/* $05412A. The step (the table at $54136). */
void MissirayTurn(uint16_t obj)
{
    jump_rel(0x054136, rd16(SUBSTATE), obj);
}

/* $054144. Step 0, bit 4 of +$23, the fade from 0 on the colours $8000, then step 2 at once. */
void MissirayTurnStart(uint16_t obj)
{
    set8(O(obj, 0x23), 4);
    wr16(TINT_LEVEL, 0);
    wr16(TINT_WHICH, 0x8000);
    addw(SUBSTATE, 2);
    MissirayTurnFade(obj);
}

/* $054158. Step 2, the tint, its level up to $E, then the launchers' order into SLOTS. */
void MissirayTurnFade(uint16_t obj)
{
    MissirayTint();
    addw(TINT_LEVEL, 1);
    if (rd16(TINT_LEVEL) != 0xE) return;
    uint16_t a1 = SLOTS;
    for (uint16_t s = 0xC680; s <= 0xC920; s += 0x60) {
        wr16(a1, s);
        a1 += 2;
    }
    addw(SUBSTATE, 2);
    (void)obj;
}

/* $054194. Step 4, the tint's step, the order shuffled 64 times by pairs of random indices,
 * then from the first, the launchers' base and the boss's target y moved $10 toward the other
 * edge (+$50 their y there). */
void MissirayTurnShuffle(uint16_t obj)
{
    MissirayTintStep();
    uint16_t a1 = SLOTS, d2 = 0;
    for (int d6 = 0; d6 < 8; d6++) {
        for (int d7 = 0; d7 < 8; d7++) {
            Random();
            uint16_t d0 = (uint16_t)((rd8(v_random) & 7) << 1);
            uint16_t d1 = (uint16_t)((rd8(v_random + 1) & 7) << 1);
            d2 = rd16((uint16_t)(a1 + d0));
            wr16((uint16_t)(a1 + d0), rd16((uint16_t)(a1 + d1)));
            wr16((uint16_t)(a1 + d1), d2);
        }
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;   /* d2.w, the last entry swapped */
    addw(SUBSTATE, 2);
    setw(obj, 0x4A, 0);
    if (rd16(FLIPPED)) {
        wr16(LAUNCHER_BASE, 0xB8);
        addw(O(obj, 0x4E), -0x10);
        setw(obj, 0x50, 0xB8);
        return;
    }
    wr16(LAUNCHER_BASE, 0xC8);
    addw(O(obj, 0x4E), 0x10);
    setw(obj, 0x50, 0xFF48);
}

/* $05420A. Step 6, the launcher in turn, when idle, to its rising mode's next state toward
 * +$50, $18 frames. */
void MissirayTurnLauncher(uint16_t obj)
{
    MissirayTintStep();
    uint16_t a0 = rd16((uint16_t)(SLOTS + w(obj, 0x4A)));
    if (rd8(O(a0, 0x52))) return;
    addw(O(a0, 4), 2);
    wr8(O(a0, 0x50), 1);
    wr16(O(a0, 0x4E), w(obj, 0x50));
    setw(obj, 0x48, 0x18);
    addw(SUBSTATE, 2);
}

/* $05423C. Step 8, the frames down, then the next launcher (step 6), after the eighth, $50
 * frames of the move at 2 a frame the way +$50 points, with a sound. */
void MissirayTurnNextLauncher(uint16_t obj)
{
    MissirayTintStep();
    addw(O(obj, 0x48), -1);
    if (w(obj, 0x48)) return;
    addw(O(obj, 0x4A), 2);
    if (w(obj, 0x4A) != 0x10) {
        addw(SUBSTATE, -2);
        return;
    }
    setw(obj, 0x48, 0x50);
    addw(SUBSTATE, 2);
    QueueSoundUnless2(0x57);
    if (!bit8(O(obj, 0x50), 7)) {
        wr16(TURN_DY, 2);
        return;
    }
    wr16(TURN_DY, 0xFFFE);
}

/* $054284. Step $A, the move, at its end +$4E the y and the launchers' offsets cleared. */
void MissirayTurnMove(uint16_t obj)
{
    MissirayTintStep();
    addw(O(obj, 0x14), (int16_t)rd16(TURN_DY));
    addw(O(obj, 0x48), -1);
    if (w(obj, 0x48)) return;
    wr16(TURN_DY, 0);
    addw(SUBSTATE, 2);
    setw(obj, 0x4E, w(obj, 0x14));
    FOR_LAUNCHERS(a0, obj) {
        wr16(O(a0, 0x4C), 0);
        wr16(O(a0, 0x4E), 0);
    }
}

/* $0542C0. Step $C, bit 4 of +$23 off, the tint's step, the pattern over. */
void MissirayTurnEnd(uint16_t obj)
{
    clr8(O(obj, 0x23), 4);
    MissirayTintStep();
    attack_done(obj);
}

/* ---- pattern $10, the picture upright ---- */

/* $0542CE. The step (the table at $542DA). */
void MissirayRedraw(uint16_t obj)
{
    jump_rel(0x0542DA, rd16(SUBSTATE), obj);
}

/* $0542E4. Step 0, not flipped, the body's line centre $A0, the boxes. */
void MissirayRedrawStart(uint16_t obj)
{
    MissirayTintStep();
    wr16(FLIPPED, 0);
    wr16(LINE_BASE, 0xA0);
    wr32(O(obj, 0x2C), 0xF40CE41Cu);
    wr32(O(obj, 0x28), 0xF010E41Cu);
    addw(SUBSTATE, 2);
}

/* $05430A. Step 2, when no job runs, the first piece. */
void MissirayRedrawA(uint16_t obj)
{
    MissirayTintStep();
    if (job_running()) return;
    addw(SUBSTATE, 2);
    MissirayPlaneA();
    (void)obj;
}

/* $05431E. Step 4, the second. */
void MissirayRedrawB(uint16_t obj)
{
    MissirayTintStep();
    if (job_running()) return;
    addw(SUBSTATE, 2);
    MissirayPlaneB();
    (void)obj;
}

/* $054332. Step 6, the third, the fade's level $E. */
void MissirayRedrawC(uint16_t obj)
{
    MissirayTintStep();
    if (job_running()) return;
    addw(SUBSTATE, 2);
    MissirayPlaneC();
    wr16(TINT_LEVEL, 0xE);
    (void)obj;
}

/* $05434C. Step 8, the tint, its level down, under 0 the pattern ends. */
void MissirayRedrawFade(uint16_t obj)
{
    MissirayTint();
    addw(TINT_LEVEL, -1);
    if ((int16_t)rd16(TINT_LEVEL) >= 0) return;
    attack_done(obj);
}

/* ---- pattern 8, the picture upside down ---- */

/* $05435C. The step (the table at $54368). */
void MissirayRedrawFlipped(uint16_t obj)
{
    jump_rel(0x054368, rd16(SUBSTATE), obj);
}

/* $054372. Step 0, flipped, the boxes, the body's line centre $C0. */
void MissirayRedrawFlippedStart(uint16_t obj)
{
    wr16(FLIPPED, 1);
    wr32(O(obj, 0x2C), 0xF40CE41Cu);
    wr32(O(obj, 0x28), 0xF010E41Cu);
    wr16(LINE_BASE, 0xC0);
    addw(SUBSTATE, 2);
}

/* $054394. Step 2, the first piece upside down. */
void MissirayRedrawFlippedA(uint16_t obj)
{
    MissirayTintStep();
    if (job_running()) return;
    addw(SUBSTATE, 2);
    MissirayPlaneAFlipped();
    (void)obj;
}

/* $0543A8. Step 4, the second. */
void MissirayRedrawFlippedB(uint16_t obj)
{
    MissirayTintStep();
    if (job_running()) return;
    addw(SUBSTATE, 2);
    MissirayPlaneBFlipped();
    (void)obj;
}

/* $0543BC. Step 6, the third, the fade's level $E. */
void MissirayRedrawFlippedC(uint16_t obj)
{
    MissirayTintStep();
    if (job_running()) return;
    addw(SUBSTATE, 2);
    MissirayPlaneCFlipped();
    wr16(TINT_LEVEL, 0xE);
    (void)obj;
}

/* $0543D6. Step 8, the tint, its level down, under 0 the pattern ends. */
void MissirayRedrawFlippedFade(uint16_t obj)
{
    MissirayTint();
    addw(TINT_LEVEL, -1);
    if ((int16_t)rd16(TINT_LEVEL) >= 0) return;
    attack_done(obj);
}

/* ---- shared ---- */

/* $05440C. SLOTS cleared, then eight free slots (type $10) into it, 0 when all were found, else
 * (never ran) those found are freed and 1 is returned. */
uint16_t MissirayClaimSlots(void)
{
    uint16_t a3 = SLOTS;
    for (int i = 0; i < 8; i++) {
        wr16(a3, 0);
        a3 += 2;
    }
    a3 = SLOTS;
    int found = 1;
    for (int i = 0; i < 8; i++) {
        uint16_t a0, type;
        if (!FreeSlot28(&a0, &type)) {
            found = 0;
            break;
        }
        wr16(a0, 0x10);
        wr16(a3, a0);
        a3 += 2;
    }
    if (found) {
        reg_a3 = 0xFFFF0000u | a3;
        return 0;
    }
    /* never ran, the slots freed (a cleared entry writes to ROM, which changes nothing) */
    a3 = SLOTS;
    for (int i = 0; i < 8; i++) {
        uint16_t a0 = rd16(a3);
        a3 += 2;
        if (a0) wr16(O(a0, 2), 0x1000);
    }
    reg_a3 = 0xFFFF0000u | a3;
    return 1;
}

/* $05450E. The fade's position on by 2 round the cycle of 15 levels (the table at $54542) into
 * its level, then the tint. */
void MissirayTintStep(void)
{
    addw(TINT_STEP, 2);
    if (rd16(TINT_STEP) == 0x1E) wr16(TINT_STEP, 0);
    wr16(TINT_LEVEL, rom16(TINT_CYCLE + rd16(TINT_STEP)));
    MissirayTint();
}

/* $054528. Palette line 3 tinted by the fade's level (even) on its colours TINT_WHICH. */
void MissirayTint(void)
{
    TintColours((uint16_t)(rd16(TINT_LEVEL) & 0xE), 0xF, rd16(TINT_WHICH), LINE3);
}

/* $05472E. The flashes, nothing during the turn, while the pause counts, it runs down only
 * when the player is within $20 ($40 above the easiest setting), then the pause again ($40
 * flipped, $80 upright) and two flashes (type $404) $C either side of the boss, $20 above it
 * (kind $18) or, flipped, $20 below (kind 8), with their shots' boxes. */
void MissirayFire(uint16_t obj)
{
    if (rd16(TURN_DY)) return;
    if ((int16_t)rd16(FIRE_PAUSE) >= 0) {
        uint16_t d1, d2;
        uint32_t d3;
        uint16_t d0 = PlayerDistance(obj, &d1, &d2, &d3);
        d1 = 0x20;
        if (rd16(v_difficulty)) d1 = (uint16_t)(d1 + d1);
        if (d0 > d1) return;
        addw(FIRE_PAUSE, -1);
        return;
    }
    wr16(FIRE_PAUSE, rd16(FLIPPED) ? 0x40 : 0x80);
    uint16_t d5 = (uint16_t)(0xC + w(obj, 0x10)), d6, d4;
    if (!rd16(FLIPPED)) {
        d6 = (uint16_t)(w(obj, 0x14) - 0x20);
        d4 = 0x18;
    } else {
        d6 = (uint16_t)(w(obj, 0x14) + 0x20);
        d4 = 8;
    }
    MissiraySpawnFlash(0xF010F804u, d4, d5, d6, obj);
    d5 = (uint16_t)(w(obj, 0x10) - 0xC);
    if (!rd16(FLIPPED)) {
        d6 = (uint16_t)(w(obj, 0x14) - 0x20);
        d4 = 0x18;
    } else {
        d6 = (uint16_t)(w(obj, 0x14) + 0x20);
        d4 = 8;
    }
    MissiraySpawnFlash(0xF010FC08u, d4, d5, d6, obj);
}

/* $0547D8. A flash (type $404) at (x, y) in a free slot, $20 frames, its offset from the boss
 * (+$4A, +$4C), the kind (+$50), the shot's boxes (+$54), the boss (+$48), a sound. */
void MissiraySpawnFlash(uint32_t boxes, uint16_t kind, uint16_t x, uint16_t y, uint16_t obj)
{
    uint16_t a0, type;
    if (!FreeSlot28(&a0, &type)) return;
    wr16(a0, 0x404);
    wr16(O(a0, 2), 0xEC00);
    wr32(O(a0, 8), 0xE9680);
    wr16(O(a0, 0xE), 0x8480);
    wr16(O(a0, 0x10), x);
    wr16(O(a0, 0x14), y);
    wr16(O(a0, 4), 0);
    wr16(O(a0, 0x46), 0x20);
    wr16(O(a0, 0x4A), (uint16_t)(x - w(obj, 0x10)));
    wr16(O(a0, 0x4C), (uint16_t)(y - w(obj, 0x14)));
    wr16(O(a0, 0x50), kind);
    wr32(O(a0, 0x54), boxes);
    wr16(O(a0, 0x48), obj);
    QueueSoundUnless2(0xCE);
}

/* ---- the launchers ---- */

/* $054458. Type $3D4, by its mode +$50 (the table at $5446C, firing, rising, dying). */
void MissirayLauncher(uint16_t obj)
{
    uint16_t d0 = (uint16_t)((rd8(O(obj, 0x50)) & 3) << 1);
    jump_rel(0x05446C, d0, obj);
}

/* $054472. The rising mode, its state (the table at $5447E). */
void MissirayLauncherRising(uint16_t obj)
{
    jump_rel(0x05447E, w(obj, 4), obj);
}

/* $054484. State 0, idle. */
void MissirayLauncherIdle(uint16_t obj)
{
    wr8(O(obj, 0x52), 0);
}

/* $05448A. State 2, busy, before the boss's state $10, done at once, else the angle on by
 * $10 and the sway at $40, at a half turn done, harmful, state 4, a sound. */
void MissirayLauncherRise(uint16_t obj)
{
    wr8(O(obj, 0x52), 1);
    if (rd16(BOSS_STATE) >= 0x10) {
        addw(O(obj, 0x48), 0x10);
        MissirayLauncherSway(0x40, obj);
        setw(obj, 0x48, (uint16_t)(w(obj, 0x48) & 0x3F0));
        if (w(obj, 0x48) != 0x200) return;
    }
    set8(O(obj, 0x21), 6);
    next_state(obj);
    QueueSoundUnless2(0x57);
}

/* $0544CA. State 4, the offset eased toward its target (four steps a frame from the boss's
 * state $10), there, harmless, the target cleared, state 0. */
void MissirayLauncherSettle(uint16_t obj)
{
    MissirayLauncherEase(obj);
    if (rd16(BOSS_STATE) >= 0x10) {
        MissirayLauncherEase(obj);
        MissirayLauncherEase(obj);
        MissirayLauncherEase(obj);
    }
    if (w(obj, 0x4C) != w(obj, 0x4E)) return;
    clr8(O(obj, 0x21), 6);
    setw(obj, 0x4E, 0);
    setw(obj, 4, 0);
}

/* $0544F4. +$4C a step toward +$4E. */
void MissirayLauncherEase(uint16_t obj)
{
    int16_t d0 = (int16_t)(w(obj, 0x4E) - w(obj, 0x4C));
    if (!d0) return;
    if (d0 >= 0) addw(O(obj, 0x4C), 1);
    else addw(O(obj, 0x4C), -1);
}

/* $054560. The firing mode, its state (the table at $5456C). */
void MissirayLauncherFiring(uint16_t obj)
{
    jump_rel(0x05456C, w(obj, 4), obj);
}

/* $054576. State 0, idle. */
void MissirayLauncherRest(uint16_t obj)
{
    wr8(O(obj, 0x52), 0);
}

/* $05457C. State 2, busy, after the delay, state 4 and the shot in the slot +$54 at the
 * launcher, a dart when +$51 is 1, else a missile standing. */
void MissirayLauncherLaunch(uint16_t obj)
{
    wr8(O(obj, 0x52), 1);
    addw(O(obj, 0x48), -1);
    if ((int16_t)w(obj, 0x48) >= 0) return;
    setw(obj, 0x48, 0);
    next_state(obj);
    if (rd8(O(obj, 0x51)) != 1) {
        reg_d2 = 0xFFFF0000u;   /* d2, the speed passed */
        MissileStanding(w(obj, 0x54), w(obj, 0x10), w(obj, 0x14), 0xFFFF0000u, 0xFFFFE000u);
        return;
    }
    reg_d2 = 0x2800;
    DartInit(w(obj, 0x54), w(obj, 0x10), w(obj, 0x14), 0x2800);
}

/* $0545D8. State 4, the recoil's sway at $40 to a half turn. */
void MissirayLauncherRecoil(uint16_t obj)
{
    addw(O(obj, 0x48), 0x10);
    MissirayLauncherSway(0x40, obj);
    setw(obj, 0x48, (uint16_t)(w(obj, 0x48) & 0x1F0));
    if (w(obj, 0x48) != 0x100) return;
    next_state(obj);
}

/* $0545FA. +$4C from the sine of the angle +$48 times the amplitude. */
void MissirayLauncherSway(uint16_t amplitude, uint16_t obj)
{
    uint16_t d1 = (uint16_t)(w(obj, 0x48) & 0x1FE);
    reg_a3 = SINE;
    int32_t p = (int32_t)(int16_t)rom16(SINE - 0x80 + d1) * (int16_t)amplitude;
    setw(obj, 0x4C, (uint16_t)((uint32_t)p >> 16));
}

/* $054616. State 6, the sway at $20 round to 0, then $40 frames. */
void MissirayLauncherReturn(uint16_t obj)
{
    addw(O(obj, 0x48), 0x10);
    MissirayLauncherSway(0x20, obj);
    setw(obj, 0x48, (uint16_t)(w(obj, 0x48) & 0x1F0));
    if (w(obj, 0x48) != 0) return;
    setw(obj, 0x48, 0x40);
    next_state(obj);
}

/* $05463E. State 8, the frames down, then state 0. */
void MissirayLauncherWait(uint16_t obj)
{
    addw(O(obj, 0x48), -1);
    if (w(obj, 0x48)) return;
    setw(obj, 4, 0);
}

/* $05464A. The dying mode (never run), its state (the table at $54656). */
void MissirayLauncherDying(uint16_t obj)
{
    jump_rel(0x054656, w(obj, 4), obj);
}

/* $05465C. State 0 (never run), the delay, then upward at 4 a frame unless flipped or
 * turning. */
void MissirayLauncherDeathWait(uint16_t obj)
{
    addw(O(obj, 0x48), -1);
    if (w(obj, 0x48)) return;
    next_state(obj);
    if (rd16(FLIPPED)) return;
    if (rd16(TURN_DY)) return;
    wr32(O(obj, 0x1C), 0xFFFC0000u);
}

/* $05467C. State 2 (never run), the fall gains $1000 a frame, past y $180 the object freed,
 * every 7 frames a spark. */
void MissirayLauncherFall(uint16_t obj)
{
    addl(O(obj, 0x1C), 0x1000);
    if ((int16_t)w(obj, 0x14) > 0x180) {
        setw(obj, 2, 0x1000);
        return;
    }
    addw(O(obj, 0x48), -1);
    if ((int16_t)w(obj, 0x48) >= 0) return;
    MissirayLauncherSpark(obj);
    setw(obj, 0x48, 6);
}

/* $0546A6. A spark (Spark160) in a free slot at the launcher with one of the eight arts at
 * $546DE by the random number, in front (never run). */
void MissirayLauncherSpark(uint16_t obj)
{
    uint16_t a0, type;
    if (!FreeSlot28(&a0, &type)) return;
    Random();
    Spark160(a0);
    uint16_t d0 = (uint16_t)((rd16(v_random) & 7) << 2);
    wr32(O(a0, 8), rom32(SPARK_ARTS + d0));
    wr16(O(a0, 0x10), w(obj, 0x10));
    wr16(O(a0, 0x14), w(obj, 0x14));
    wr16(O(a0, 0xE), rd16(O(a0, 0xE)) | 0x8000);
}

/* $0546FE. State 4 (never run), nothing. */
void MissirayLauncherGone(uint16_t obj)
{
    (void)obj;
}

/* ---- the flashes and their shots ---- */

/* $054832. Type $404, its state (the table at $5483E). */
void MissirayFlash(uint16_t obj)
{
    BossStateRel(obj, 0x05483E);
}

/* $054842. State 0, at its offset from the boss (+$48), after $20 frames freed, and the shot
 * (type $404, state 2) in a free slot at its place, art $300, its boxes from +$54, $96 damage,
 * upward at $4650 with its gravity $2000 for kind $18, else downward at -$4650 with -$2000,
 * flipped vertically. */
void MissirayFlashFollow(uint16_t obj)
{
    uint16_t a4 = w(obj, 0x48);
    setw(obj, 0x10, (uint16_t)(rd16(O(a4, 0x10)) + w(obj, 0x4A)));
    setw(obj, 0x14, (uint16_t)(rd16(O(a4, 0x14)) + w(obj, 0x4C)));
    addw(O(obj, 0x46), -1);
    if (w(obj, 0x46)) return;
    setw(obj, 2, 0x1000);
    uint16_t a0, type;
    if (!FreeSlot28(&a0, &type)) return;
    wr16(a0, 0x404);
    wr16(O(a0, 2), 0x8E00);
    wr16(O(a0, 4), 2);
    wr16(O(a0, 0x10), w(obj, 0x10));
    wr16(O(a0, 0x14), w(obj, 0x14));
    wr16(O(a0, 0xE), 0x4344);
    wr16(O(a0, 8), 0x300);
    wr16(O(a0, 0xA), 0xFCF0);
    wr8(O(a0, 0x21), 0x40);
    wr32(O(a0, 0x2C), rd32(O(obj, 0x54)));
    wr16(O(a0, 0x26), 0x96);
    if (w(obj, 0x50) != 0x18) {
        wr32(O(a0, 0x1C), 0x4650);
        wr32(O(a0, 0x48), 0x2000);
        wr16(O(a0, 0xE), rd16(O(a0, 0xE)) | 0x1000);
        return;
    }
    wr32(O(a0, 0x1C), 0xFFFFB9B0u);
    wr32(O(a0, 0x48), 0xFFFFE000u);
}

/* $0548E4. State 2, the shot's y speed under its gravity +$48. */
void MissirayShotFall(uint16_t obj)
{
    addl(O(obj, 0x1C), rd32(O(obj, 0x48)));
}

/* ---- the exit ship (never run) ---- */

/* $0549E2. Type $410, its state (the words at $549F2 from $54A02). */
void ExitShip(uint16_t obj)
{
    cpu_charge_insn(12 + 14 + 16 + 8);
    BossState(obj, 0x0549F2, 0x054A02);
}

/* $054A02. An rts. */
void ExitShipNone(uint16_t obj)
{
    (void)obj;
    cpu_charge_insn(16);
}

/* $054A04. State 0, its sprite, falling at 1 a frame. */
void ExitShipInit(uint16_t obj)
{
    next_state(obj);
    setw(obj, 2, 0xED00);
    setw(obj, 0xE, 0x2B00);
    wr8(O(obj, 0x20), 0x14);
    wr32(O(obj, 0x1C), 0x10000);
    wr32(O(obj, 8), 0xECEAC);
    setw(obj, 0xC, 0);
}

/* (loc_54A3C) The Valkirie placed $10 under it, $B to the right. */
static void carry(uint16_t obj)
{
    uint16_t a0 = VALKIRIE;
    wr16(O(a0, 0x14), (uint16_t)(w(obj, 0x14) + 0x10));
    wr16(O(a0, 0x10), (uint16_t)(w(obj, 0x10) + 0xB));
}

/* $054A30. State 2, down to y $120, the Valkirie carried. */
void ExitShipDescend(uint16_t obj)
{
    if ((int16_t)(w(obj, 0x14) - 0x120) >= 0) next_state(obj);
    carry(obj);
}

/* $054A5A. State 4, slowing by $200 a frame, at y $140 it stops at $130 with the hatch
 * closed (+$48 4). */
void ExitShipSettle(uint16_t obj)
{
    addl(O(obj, 0x1C), (uint32_t)-0x200);
    if ((int16_t)(w(obj, 0x14) - 0x140) >= 0) {
        next_state(obj);
        setw(obj, 0x14, 0x130);
        wr32(O(obj, 0x1C), 0);
        setw(obj, 0x48, 4);
    }
    carry(obj);
}

/* (loc_54B30) The hatch's picture by +$48 (the five lists at $54B3E). */
static void hatch(uint16_t obj)
{
    DrawChunksByColumn(rom32(HATCHES + w(obj, 0x48)));
}

/* $054A80. State 6, the Valkirie's y $150, every fourth frame the hatch opens a step, open,
 * $28 frames. */
void ExitShipOpen(uint16_t obj)
{
    wr16(VALKIRIE_Y, 0x150);
    if (!(rd16(v_gameFrames) & 3)) {
        addw(O(obj, 0x48), 4);
        if ((int16_t)(w(obj, 0x48) - 0x10) >= 0) {
            next_state(obj);
            setw(obj, 0x4A, 0x28);
        }
    }
    hatch(obj);
}

/* $054AAA. State 8, the frames, then the other picture. */
void ExitShipWait(uint16_t obj)
{
    addw(O(obj, 0x4A), -1);
    if ((int16_t)w(obj, 0x4A) >= 0) return;
    next_state(obj);
    wr32(O(obj, 8), 0xECE90);
    setw(obj, 0xC, 0);
}

/* $054AC4. State $A, leftward, faster, past x $150 state $C. */
void ExitShipLeave(uint16_t obj)
{
    ExitShipAccelerate(obj);
    if ((int16_t)(w(obj, 0x10) - 0x150) >= 0) return;
    next_state(obj);
}

/* $054AD8. State $C, faster, every fourth frame the hatch closes a step, closed, the Valkirie
 * rises at 1.5 a frame with bit 9 of its +2 set. */
void ExitShipClose(uint16_t obj)
{
    ExitShipAccelerate(obj);
    if (!(rd16(v_gameFrames) & 3)) {
        addw(O(obj, 0x48), -4);
        if (!w(obj, 0x48)) {
            next_state(obj);
            uint16_t a0 = VALKIRIE;
            wr32(O(a0, 0x1C), 0xFFFE8000u);
            set8(O(a0, 2), 1);
        }
    }
    hatch(obj);
}

/* $054B06. State $E, stopped, the first picture, the stage ends. */
void ExitShipDone(uint16_t obj)
{
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 8), 0xECEAC);
    setw(obj, 0xC, 0);
    wr8(STAGE_END, 1);
}

/* $054B1E. The x speed down by $C00 a frame until under -1. */
void ExitShipAccelerate(uint16_t obj)
{
    if ((int16_t)w(obj, 0x18) < -1) return;
    addl(O(obj, 0x18), (uint32_t)-0xC00);
}
