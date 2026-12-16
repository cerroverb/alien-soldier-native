/* Deep Strider (type $19C), the boss of stage 8, a metasprite of 13 parts after the boss's slot
 * placed from its legs' angles (+$56, +$1DC, +$1DE, +$23C, +$23E, the last three of +$1DC at
 * $9400), walking in, jumping over the player, hopping, standing to fire, flying, and holding
 * the player. Alien Soldier's instructions, routine by routine. */
#include "game.h"

#define STRIDER_STATES  0x03E5CAu   /* the state table, offsets from $3E5F4 */
#define STRIDER_GOALS   0x03EE14u   /* the three map x's it jumps to, by +$29C */
#define LEG_ANGLES      0x9400u     /* three words, the last three of +$1DC */
#define HOLD_FLAGS      0x825Cu     /* byte, bit 1 the hold asked of the player, bits 0 and 2 the hold on */
#define HOLD_FRAMES     0x824Eu     /* word, the hold's frames */
#define HOLD_X          0x8250u     /* words, the hold's place */
#define HOLD_Y          0x8252u

static void StriderFlyEnd(uint16_t obj);

/* $03EED8. The angles kept to $1FF, +$1DC pushed into the three at $9400, the parts' angles
 * (+$B6, +$116, ...) from them and the arms' (+$23C, +$23E), then the parts placed (the
 * metasprite code at loc_343DE, sub_34698 for 13 parts, then sub_3483E over v_scratch + 2 of
 * them from the legs' slots). */
void StriderParts(uint16_t obj)
{
    cpu_charge_insn(646);   /* by instruction to the jmp (the fit was 674 and 26 after) */
    wr16(obj + 0x56, rd16(obj + 0x56) & 0x1FF);
    wr16(obj + 0x1DC, rd16(obj + 0x1DC) & 0x1FF);
    wr16(obj + 0x1DE, rd16(obj + 0x1DE) & 0x1FF);
    wr16(obj + 0x23C, rd16(obj + 0x23C) & 0x1FF);
    wr16(obj + 0x23E, rd16(obj + 0x23E) & 0x1FF);
    uint16_t d0 = rd16(obj + 0x1DC);
    for (int k = 0; k < 3; k++) {
        uint16_t old = rd16(LEG_ANGLES + 2 * k);
        wr16(LEG_ANGLES + 2 * k, d0);
        d0 = old;
    }
    wr16(obj + 0xB6, rd16(obj + 0x1DC));
    uint16_t a0 = rd16(LEG_ANGLES), a1 = rd16(LEG_ANGLES + 2), a2 = rd16(LEG_ANGLES + 4);
    wr16(obj + 0x116, (uint16_t)(a0 * 2));
    wr16(obj + 0x176, (uint16_t)(a1 * 3));
    wr16(obj + 0x1D6, (uint16_t)(0x100 - rd16(obj + 0x1DC)));
    wr16(obj + 0x236, (uint16_t)(0x100 - a0 * 2));
    wr16(obj + 0x296, (uint16_t)(0x100 - a1 * 3));
    uint16_t d1 = (uint16_t)(0x100 - a2 * 4);
    wr16(obj + 0x2F6, d1);
    uint16_t d2 = d1;
    wr16(obj + 0x356, (uint16_t)(d1 + 0x80 + rd16(obj + 0x23E)));
    d2 = (uint16_t)(d2 - 0x80 - rd16(obj + 0x23E));
    wr16(obj + 0x3B6, d2);
    wr16(obj + 0x4D6, (uint16_t)(rd16(obj + 0xB6) + 0x80 + rd16(obj + 0x23C)));
    d2 = (uint16_t)(rd16(obj + 0x116) - 0x80 + rd16(obj + 0x1DE));
    wr16(obj + 0x416, d2);
    wr16(obj + 0x476, d2);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    MetaUpdate4(obj, 12);
}

/* $03ED9C. The landing's dust, four sparks (FourSparks) at +$D0's x, y $150. */
void StriderDust(uint16_t obj)
{
    FourSparks(rd16(obj + 0xD0), 0x150);
}

/* $03EDFC. The map x of the goal at +$29C (the three at $3EE14) on the screen, from the
 * camera's x less $710, d2 0. */
uint16_t StriderGoalX(uint16_t obj)
{
    reg_d2 = 0;
    uint16_t x = rom16(STRIDER_GOALS + rd16(obj + 0x29C));
    return (uint16_t)(x - (rd16(v_camX) - 0x710));
}

/* $03EDAA. A jump set, the body $180, +$11C 0, the goal (+$4F0) and y $160, the legs' angles,
 * the speed -$3C800 toward the side (+$54, negated when set) and -$60000 up. */
void StriderJumpSet(uint16_t obj)
{
    wr16(obj + 0x536, 0x180);
    wr16(obj + 0x11C, 0);
    wr16(obj + 0x4F0, StriderGoalX(obj));
    wr16(obj + 0x4F4, 0x160);
    wr16(obj + 0x56, 0x17C);
    wr16(obj + 0x1DC, 0x1FC);
    wr16(obj + 0x1DE, 0x1A0);
    wr16(obj + 0x23C, 0x20);
    wr16(obj + 0x23E, 0x1B0);
    wr32(obj + 0x4F8, 0xFFFC4800);
    wr32(obj + 0x4FC, 0xFFFA0000);
    if (rd16(obj + 0x54)) wr32(obj + 0x4F8, (uint32_t)-(int32_t)rd32(obj + 0x4F8));
}

/* $03EE1A. A jump's frame (+$11C counting), sound $4C at 3 and $4D at $32 with the dust, the
 * body's angle back 4 (3 every fourth frame), the legs toward their angles by the count, the
 * x speed toward 0 by $3000 from $30 on, the parts placed, falling $3200 a frame. Negative
 * while it is still rising or above y $1E0. */
int StriderFlight(uint16_t obj)
{
    wr16(obj + 0x11C, rd16(obj + 0x11C) + 1);
    uint16_t n = rd16(obj + 0x11C);
    if (n == 3 || n == 0x32) {
        QueueSoundUnless2(n == 3 ? 0x4C : 0x4D);
        StriderDust(obj);
    }
    wr16(obj + 0x56, rd16(obj + 0x56) - 4);
    if (!(rd16(v_gameFrames) & 3)) wr16(obj + 0x56, rd16(obj + 0x56) + 1);
    if ((int16_t)(n - 0x11) >= 0) {
        if ((int16_t)(n - 0x34) >= 0) {
            if (rd16(obj + 0x1DC) != 0x1FC) wr16(obj + 0x1DC, rd16(obj + 0x1DC) + 1);
        } else if (rd16(obj + 0x1DC) != 0x1F4) {
            wr16(obj + 0x1DC, rd16(obj + 0x1DC) - 1);
        }
    }
    if ((int16_t)(n - 0x1A) >= 0 && rd16(obj + 0x23E) != 0x1F0) wr16(obj + 0x23E, rd16(obj + 0x23E) + 1);
    if (rd16(obj + 0x1DE) != 0x1F8) wr16(obj + 0x1DE, rd16(obj + 0x1DE) + 1);
    if ((int16_t)(n - 0x30) >= 0) {
        if ((int16_t)rd16(obj + 0x4F8) < 0) wr32(obj + 0x4F8, rd32(obj + 0x4F8) + 0x3000);
        else wr32(obj + 0x4F8, rd32(obj + 0x4F8) - 0x3000);
    }
    StriderParts(obj);
    wr32(obj + 0x4FC, rd32(obj + 0x4FC) + 0x3200);
    if ((int32_t)rd32(obj + 0x4FC) < 0) return 1;
    return (int16_t)(rd16(obj + 0x14) - 0x1E0) < 0;
}

/* $03ED26. The defeat's sparks, both planes shaken by 2 and 1, every other frame a spark
 * (Spark160, the mapping $E953C or one time in four $E95DC) about the goal's x (-$10..$F) at
 * +$4F4, rising $3E000, sound $BC every 8 frames. */
void StriderDefeatSparks(uint16_t obj)
{
    wr16(v_shakeLevelA, 2);
    wr16(v_shakeLevelB, 1);
    if (bit8(v_gameFrames + 1, 0)) return;
    uint16_t slot, type;
    if (!FreeOrSpareSlot(&slot, &type)) return;
    Spark160(slot);
    wr32(slot + 8, 0xE953C);
    if (!(rd8(v_random) & 3)) wr32(slot + 8, 0xE95DC);
    uint16_t dx = (uint16_t)((rd16(v_random) & 0x1F) - 0x10);
    wr16(slot + 0x10, rd16(obj + 0x4F0));
    wr16(slot + 0x10, rd16(slot + 0x10) + dx);
    wr16(slot + 0x14, rd16(obj + 0x4F4));
    wr32(slot + 0x1C, 0xFFFC2000);
    if (rd16(v_gameFrames) & 7) return;
    QueueSoundUnless2(0xBC);
}

/* $03F062. Every 8 frames a bouncer (type $350) from the gun (+$130, +$134 and 2), 4 to the
 * side bit 3 of +$12E says, falling 16 times the cosine of the body's angle ($20 on) and
 * thrown that way 8 times the sine plus 4 times the random word. */
void StriderShot(uint16_t obj)
{
    if (rd16(v_gameFrames) & 7) return;
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot, 0x350);
    wr16(slot + 2, 0xAD80);
    wr16(slot + 0xE, 0x4411);
    wr16(slot + 8, 0);
    wr16(slot + 0xA, 0xFCFC);
    wr8(slot + 0x20, 0x10);
    wr8(slot + 0x21, 0x40);
    wr16(slot + 0x26, 0x50);
    wr32(slot + 0x2C, 0xFF01FF01);
    uint32_t spin = (uint32_t)((int32_t)(int16_t)rd16(v_random) << 2);
    uint16_t a = (uint16_t)((rd16(obj + 0x56) + 0x20) & 0x1FE);
    uint32_t vy = (uint32_t)((int32_t)(int16_t)rom16(BOSS_SINES - 0x80 + a) << 4);
    uint32_t vx = (uint32_t)((int32_t)(int16_t)rom16(BOSS_SINES + a) << 3);
    wr32(slot + 0x1C, vy);
    wr32(slot + 0x18, 0);
    wr16(slot + 0x14, rd16(obj + 0x134));
    wr16(slot + 0x14, rd16(slot + 0x14) + 2);
    wr16(slot + 0x10, rd16(obj + 0x130));
    if (bit8(obj + 0x12E, 3)) {
        wr16(slot + 0x10, rd16(slot + 0x10) - 4);
        wr32(slot + 0x18, rd32(slot + 0x18) - spin);
        wr32(slot + 0x18, rd32(slot + 0x18) - vx);
        return;
    }
    wr16(slot + 0x10, rd16(slot + 0x10) + 4);
    wr32(slot + 0x18, rd32(slot + 0x18) + spin);
    wr32(slot + 0x18, rd32(slot + 0x18) + vx);
}

/* ---- the boss ---- */

/* $03E582. Type $19C, past state 0 and once started (+8), beaten (health 0, no flash under
 * way) it starts its defeat, else the default flash and +$BC its x on the map. Then its state
 * (the table at $3E5CA). */
void DeepStrider(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 138 on entry, 86 on leaving),
     * the state's jump, move.w 12, movea.w (pc,d0) 14, adda.l 16, jmp (a0) 8 */
    uint32_t c = 12;
    if (!rd16(obj + 4)) c += 10;
    else if (c += 12 + 12, !rd16(obj + 8)) c += 10;
    else {
        c += 8 + 16;
        if (bit8(v_flashFlags, 2)) c += 10;
        else if (c += 8 + 16, bit8(v_flashFlags, 1)) c += 10;
        else if (c += 8 + 12, !rd16(v_bossHealth)) {
            cpu_charge_insn(c + 10);
            StriderDefeatStart(obj);
            return;
        } else c += 12;
        cpu_charge_insn(c + 20);
        FlashColoursDefault();
        wr16(obj + 0xBC, (uint16_t)(rd16(v_camX) + rd16(obj + 0x10)));
        c = 12 + 12 + 12;
    }
    cpu_charge_insn(c + 12 + 14 + 16 + 8);
    BossState(obj, STRIDER_STATES, 0x03E5F4);
}

/* $03E5FC. Every object but the boss and type $208 cleared. */
void StriderClearObjects(void)
{
    ClearObjectsBut(0x19C, 0x208);
}

/* $03E5F4. State 0, not started (+8 0), the objects cleared. */
void StriderClear(uint16_t obj)
{
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 8, 0);
    StriderClearObjects();
}

/* $03E60A. State 2, started, the 13 parts made (sub_343EE, the lists at $3F000, $3F038,
 * $3F046, the attribute $300), the boss's type, its boxes ($1BC6A), state 4 and the descent
 * the body $180, the goal ($B8, $60), the legs' slots $CB00, facing right, the angles, falling
 * $12000. Then this frame's descent. */
void StriderStart(uint16_t obj)
{
    wr16(obj + 8, rd16(obj + 8) + 1);
    wr16(v_scratch, 0x300);
    MetaBuildRoot(obj, 13, 0x3F000, 0x3F038, 0x3F046, obj);   /* (a4, the object itself) */
    wr16(obj, 0x19C);
    set8(obj + 0x2A2, 0);
    wr16(obj + 0x4E2, 0xD00);
    ObjectsBoxes(0x1BC6A);
    wr16(obj + 4, 4);
    wr16(obj + 0x536, 0x180);
    wr16(obj + 0x4F0, 0xB8);
    wr16(obj + 0x4F4, 0x60);
    wr16(obj + 0x48, 0xCB00);
    wr16(obj + 0x4A, 0xCB00);
    wr16(obj + 0x54, 0x100);
    wr16(obj + 0x56, 0x80);
    wr16(obj + 0x1DC, 0x1E2);
    wr16(obj + 0x23C, 0x1E0);
    wr16(obj + 0x1DE, 0x20);
    wr16(obj + 0x23E, 0x1E0);
    wr32(obj + 0x4FC, 0x12000);
    wr16(obj + 0x11C, 0);
    StriderDescend(obj);
}

/* $03E6A0. State 4, falling ($3C00 a frame more), the legs turning, from y $110 sound $4D and
 * the dust once, at y $1E0 still, $34 frames. */
void StriderDescend(uint16_t obj)
{
    if (!rd16(obj + 0x11C) && (int16_t)(rd16(obj + 0x4F4) - 0x110) >= 0) {
        wr16(obj + 0x11C, rd16(obj + 0x11C) + 1);
        QueueSoundUnless2(0x4D);
        StriderDust(obj);
    }
    wr16(obj + 0x1DC, rd16(obj + 0x1DC) + 1);
    wr32(obj + 0x4FC, rd32(obj + 0x4FC) + 0x3C00);
    if ((int16_t)(rd16(obj + 0x4F4) - 0x1E0) < 0) {
        StriderParts(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr32(obj + 0x4FC, 0);
    wr16(obj + 0x11C, 0x34);
    StriderLandWait(obj);
}

/* $03E6E4. State 6, +$11C frames, then the goal 2 (+$29C), facing right, the jump set. */
void StriderLandWait(uint16_t obj)
{
    wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
    if ((int16_t)rd16(obj + 0x11C) >= 0) {
        StriderParts(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x29C, 2);
    wr16(obj + 0x54, 0x100);
    StriderJumpSet(obj);
    StriderJumpIn(obj);
}

/* $03E700. State 8, the jump's flight to the floor, then still, $38 frames. */
void StriderJumpIn(uint16_t obj)
{
    if (StriderFlight(obj)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr32(obj + 0x4F8, 0);
    wr32(obj + 0x4FC, 0);
    wr16(obj + 0x11C, 0x38);
    StriderJumpRest(obj);
}

/* $03E71A. State $A, +$11C frames, then the hop from ($198, $160), facing left, the angles,
 * the speed -$10000 and -$80000 up, sound $4C and the dust. */
void StriderJumpRest(uint16_t obj)
{
    wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
    if ((int16_t)rd16(obj + 0x11C) >= 0) {
        StriderParts(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x4F0, 0x198);
    wr16(obj + 0x4F4, 0x160);
    wr16(obj + 0x54, 0);
    wr16(obj + 0x56, 0x1A0);
    wr16(obj + 0x1DC, 0x28);
    wr16(obj + 0x23C, 0x1E0);
    wr16(obj + 0x1DE, 0x20);
    wr16(obj + 0x23E, 0);
    wr32(obj + 0x4F8, 0xFFFF0000);
    wr32(obj + 0x4FC, 0xFFF80000);
    wr16(obj + 0x11C, 0);
    QueueSoundUnless2(0x4C);
    StriderDust(obj);
    StriderHop(obj);
}

/* $03E776. State $C, the hop (the angles back by 1, falling $3800 a frame more) down to the
 * part at +$2B4's y $120, then that y, the legs' slots $C8C0, still. */
void StriderHop(uint16_t obj)
{
    wr16(obj + 0x1DE, rd16(obj + 0x1DE) - 1);
    wr16(obj + 0x1DC, rd16(obj + 0x1DC) - 1);
    wr16(obj + 0x56, rd16(obj + 0x56) - 1);
    wr32(obj + 0x4FC, rd32(obj + 0x4FC) + 0x3800);
    if ((int32_t)rd32(obj + 0x4FC) < 0 || (int16_t)(rd16(obj + 0x2B4) - 0x120) < 0) {
        StriderParts(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x2B4, 0x120);
    wr16(obj + 0x48, 0xC8C0);
    wr16(obj + 0x4A, 0xC8C0);
    wr32(obj + 0x4F8, 0);
    wr32(obj + 0x4FC, 0);
    StriderTurnIn(obj);
}

/* $03E7B6. State $E, the body back 6 and the legs 2 a frame to $1E0, then +$11C, +$11E, +$17C
 * 0, the message 0 and the wait for the timer. */
void StriderTurnIn(uint16_t obj)
{
    wr16(obj + 0x56, rd16(obj + 0x56) - 6);
    wr16(obj + 0x1DC, rd16(obj + 0x1DC) - 2);
    wr16(obj + 0x1DC, rd16(obj + 0x1DC) & 0x1FE);
    if (rd16(obj + 0x1DC) != 0x1E0) {
        StriderParts(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x11C, 0);
    wr16(obj + 0x11E, 0);
    wr16(obj + 0x17C, 0);
    MessageStart(0);
    StriderWaitTimer(obj);
}

/* (loc_3E80C) The sway, +$1DE to a multiple of 4, while +$11E runs, it counts down, else the
 * body and the legs forward (+$17C 0, +$1DE up to $1E0, +$56 by 3, +$1DC by 2 to $1FA) or
 * back (+$1DE down to $1C0, to $1D8) for +$11C frames, at either end the next sway, 6 to $15
 * frames, a pause of 0 to 3, the other way. */
static void StriderSway(uint16_t obj)
{
    wr16(obj + 0x1DE, rd16(obj + 0x1DE) & 0x1FC);
    if ((int16_t)rd16(obj + 0x11E) >= 0) {
        wr16(obj + 0x11E, rd16(obj + 0x11E) - 1);
        StriderParts(obj);
        return;
    }
    int end;
    if (!rd16(obj + 0x17C)) {
        if (rd16(obj + 0x1DE) != 0x1E0) wr16(obj + 0x1DE, rd16(obj + 0x1DE) + 4);
        wr16(obj + 0x56, rd16(obj + 0x56) + 3);
        wr16(obj + 0x1DC, rd16(obj + 0x1DC) + 2);
        end = (int16_t)(rd16(obj + 0x1DC) - 0x1FA) >= 0;
    } else {
        if (rd16(obj + 0x1DE) != 0x1C0) wr16(obj + 0x1DE, rd16(obj + 0x1DE) - 4);
        wr16(obj + 0x56, rd16(obj + 0x56) - 3);
        wr16(obj + 0x1DC, rd16(obj + 0x1DC) - 2);
        end = (int16_t)(rd16(obj + 0x1DC) - 0x1D8) < 0;
    }
    if (!end) {
        wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
        if ((int16_t)rd16(obj + 0x11C) >= 0) {
            StriderParts(obj);
            return;
        }
    }
    wr16(obj + 0x11C, (uint16_t)((rd8(v_random) & 0xF) + 6));
    wr16(obj + 0x11E, rd16(v_random) & 3);
    wr16(obj + 0x17C, rd16(obj + 0x17C) ^ 1);
    StriderParts(obj);
}

/* $03E7F2. State $10, swaying while the stage timer runs, then +$17E $40, the flash off, the
 * camera's least x $A0 back. */
void StriderWaitTimer(uint16_t obj)
{
    if (!rd16(v_stageTimer)) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        wr16(obj + 0x17E, 0x40);
        wr8(v_flashFlags, 0);
        wr16(v_camMinX, rd16(v_camMinX) - 0xA0);
    }
    StriderSway(obj);
}

/* $03E7E8. State $12, swaying +$17E frames, then +$11C 2, the body $80 and the crouch. */
void StriderStance(uint16_t obj)
{
    wr16(obj + 0x17E, rd16(obj + 0x17E) - 1);
    if ((int16_t)rd16(obj + 0x17E) >= 0) {
        StriderSway(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x11C, 2);
    wr16(obj + 0x536, 0x80);
    StriderCrouch(obj);
}

/* $03E8A6. State $14, +$1DE down to $1C0 by 4, the body back 3 and the legs 2 a frame to
 * under $1CC. */
void StriderCrouch(uint16_t obj)
{
    wr16(obj + 0x1DE, rd16(obj + 0x1DE) & 0x1FC);
    if (rd16(obj + 0x1DE) != 0x1C0) wr16(obj + 0x1DE, rd16(obj + 0x1DE) - 4);
    wr16(obj + 0x56, rd16(obj + 0x56) - 3);
    wr16(obj + 0x1DC, rd16(obj + 0x1DC) - 2);
    if ((int16_t)(rd16(obj + 0x1DC) - 0x1CC) >= 0) {
        StriderParts(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    StriderCrouchWait(obj);
}

/* $03E8CE. State $16, +$11C frames, then $20, +$11E 0, the goal 2 on, the legs' slots
 * $CB00, the leap's speed $1E000 and -$50000 up, bit 0 of +$2A2 clear. */
void StriderCrouchWait(uint16_t obj)
{
    wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
    if ((int16_t)rd16(obj + 0x11C) >= 0) {
        StriderParts(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x11C, 0x20);
    wr16(obj + 0x11E, 0);
    wr16(obj + 0x29C, rd16(obj + 0x29C) + 2);
    wr16(obj + 0x48, 0xCB00);
    wr16(obj + 0x4A, 0xCB00);
    wr32(obj + 0x4F8, 0x1E000);
    wr32(obj + 0x4FC, 0xFFFB0000);
    clr8(obj + 0x2A2, 0);
    StriderLeap(obj);
}

/* (loc_3E952) The stand, state $1A, the hold's bit 0 clear, +$141 $10, +$534 $18, the legs'
 * slots $CB00, still, +$11C $10 frames on the easiest setting, else 4 to $43 at random. Then
 * this frame's stand. */
static void StriderStandStart(uint16_t obj)
{
    wr16(obj + 4, 0x1A);
    clr8(HOLD_FLAGS, 0);
    wr8(obj + 0x141, 0x10);
    wr16(obj + 0x534, 0x18);
    wr16(obj + 0x48, 0xCB00);
    wr16(obj + 0x4A, 0xCB00);
    wr32(obj + 0x4F8, 0);
    wr32(obj + 0x4FC, 0);
    if (!rd16(v_difficulty)) wr16(obj + 0x11C, 0x10);
    else wr16(obj + 0x11C, (uint16_t)((rd16(v_random) & 0x3F) + 4));
    StriderStand(obj);
}

/* $03E90A. State $18, the leap (the body 6 and the legs 1 a frame, the x speed down $C00,
 * falling $3C00 more, from y $150 sound $4D and the dust once) to y $1E0, then +$17C $B and
 * the stand. */
void StriderLeap(uint16_t obj)
{
    if (!rd16(obj + 0x11E) && (int16_t)(rd16(obj + 0x4F4) - 0x150) >= 0) {
        wr16(obj + 0x11E, rd16(obj + 0x11E) + 1);
        QueueSoundUnless2(0x4D);
        StriderDust(obj);
    }
    wr16(obj + 0x56, rd16(obj + 0x56) + 6);
    wr16(obj + 0x1DC, rd16(obj + 0x1DC) + 1);
    wr32(obj + 0x4F8, rd32(obj + 0x4F8) - 0xC00);
    wr32(obj + 0x4FC, rd32(obj + 0x4FC) + 0x3C00);
    if ((int16_t)(rd16(obj + 0x4F4) - 0x1E0) < 0) {
        StriderParts(obj);
        return;
    }
    wr16(obj + 0x17C, 0xB);
    StriderStandStart(obj);
}

/* (loc_3E9DC) The flight, state $26, +$534 1, +$11C and +$11E 0, +$17C $BF, the body and
 * +$536 $180, the legs' angles, the goal's x and y $1B0. */
static void StriderFlyStart(uint16_t obj)
{
    wr16(obj + 4, 0x26);
    wr16(obj + 0x534, 1);
    wr16(obj + 0x11C, 0);
    wr16(obj + 0x11E, 0);
    wr16(obj + 0x17C, 0xBF);
    wr16(obj + 0x56, 0x180);
    wr16(obj + 0x536, 0x180);
    wr16(obj + 0x1DC, 0x1F4);
    wr16(obj + 0x23C, 0);
    wr16(obj + 0x1DE, 0x1E0);
    wr16(obj + 0x4F0, StriderGoalX(obj));
    wr16(obj + 0x4F4, 0x1B0);
    StriderFly(obj);
}

/* (loc_3EB24) The jump over the player, +$141 $12, +$17E 0, state $1C, the side from the goal
 * (+$29C 0, right, 4 on, left, else the player's side), the jump set. */
static void StriderJumpStart(uint16_t obj)
{
    wr8(obj + 0x141, 0x12);
    wr16(obj + 0x17E, 0);
    wr16(obj + 4, 0x1C);
    uint16_t goal = rd16(obj + 0x29C);
    int left;
    if (!goal) {
        left = 0;
    } else if ((int16_t)(goal - 4) >= 0) {
        left = 1;
    } else {
        uint16_t dx, dy;
        uint32_t one;
        PlayerDistance(obj, &dx, &dy, &one);
        left = (int16_t)dx < 0;
    }
    wr16(obj + 0x54, left ? 0 : 0x100);
    StriderJumpSet(obj);
    StriderJumpOver(obj);
}

/* $03E99A. State $1A, +$11C frames, then +$17C down, from $A on the jump, run out, the
 * flight, between, the jump unless the player is on the ground (bit 0 of the action) and a
 * random pick says the flight (1 in 8, or 1 in 2 while bit 6). */
void StriderStand(uint16_t obj)
{
    wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
    if ((int16_t)rd16(obj + 0x11C) >= 0) {
        StriderParts(obj);
        return;
    }
    wr16(obj + 0x17C, rd16(obj + 0x17C) - 1);
    if ((int16_t)(rd16(obj + 0x17C) - 0xA) >= 0) {
        StriderJumpStart(obj);
        return;
    }
    if ((int16_t)rd16(obj + 0x17C) >= 0) {
        if (!bit8(v_playerAction, 0)) {
            StriderJumpStart(obj);
            return;
        }
        uint16_t mask = bit8(v_playerAction, 6) ? 1 : 7;
        if (rd16(v_random) & mask) {
            StriderJumpStart(obj);
            return;
        }
    }
    StriderFlyStart(obj);
}

/* $03EA20. State $26, facing the player, the body's angle swinging between $178 and $190
 * (+$11E the way), the climb (+$11C, up by $1000 a frame to -$10000, to y $170, down by $C00
 * to $10000, to y $160, the end once +$17C has run out), +$17C down, a shot every 8 frames
 * once it is under $9F. */
void StriderFly(uint16_t obj)
{
    uint16_t dx, dy;
    uint32_t one, c;
    cpu_charge_insn(20);
    PlayerDistance(obj, &dx, &dy, &one);
    wr16(obj + 0x54, 0x100);
    c = 16 + 4 + 10;
    if ((int16_t)dx < 0) { wr16(obj + 0x54, 0); c = 16 + 4 + 8 + 16; }
    c += 12;
    if (!rd16(obj + 0x11E)) {
        c += 8 + 16 + 16;
        wr16(obj + 0x56, rd16(obj + 0x56) + 1);
        if (rd16(obj + 0x56) == 0x190) { wr16(obj + 0x11E, rd16(obj + 0x11E) ^ 1); c += 10 + 20; }
        else c += 8 + 10;
    } else {
        c += 10 + 16 + 16;
        wr16(obj + 0x56, rd16(obj + 0x56) - 1);
        if (rd16(obj + 0x56) == 0x178) { wr16(obj + 0x11E, rd16(obj + 0x11E) ^ 1); c += 8 + 20; }
        else c += 10;
    }
    c += 12;
    if (rd16(obj + 0x11C)) {
        c += 8 + 32;
        wr32(obj + 0x4FC, rd32(obj + 0x4FC) + 0xC00);
        if ((int32_t)rd32(obj + 0x4FC) < 0) c += 10;
        else if ((int32_t)(rd32(obj + 0x4FC) - 0x10000) < 0) c += 8 + 24 + 10;
        else { wr32(obj + 0x4FC, 0x10000); c += 8 + 24 + 8 + 24; }
        c += 16;
        if ((int16_t)(rd16(obj + 0x4F4) - 0x160) >= 0) {
            c += 8 + 12;
            if ((int16_t)rd16(obj + 0x17C) < 0) {
                cpu_charge_insn(c + 10);
                StriderFlyEnd(obj);
                return;
            }
            wr16(obj + 0x11C, rd16(obj + 0x11C) ^ 1);
            c += 12 + 10 + 20;
        } else c += 10;
    } else {
        c += 10 + 32;
        wr32(obj + 0x4FC, rd32(obj + 0x4FC) - 0x1000);
        if ((int32_t)rd32(obj + 0x4FC) >= 0) c += 10;
        else if ((int32_t)(rd32(obj + 0x4FC) - 0xFFFF0000u) >= 0) c += 8 + 24 + 10;
        else { wr32(obj + 0x4FC, 0xFFFF0000); c += 8 + 24 + 8 + 24; }
        c += 16;
        if ((int16_t)(rd16(obj + 0x4F4) - 0x170) < 0) { wr16(obj + 0x11C, rd16(obj + 0x11C) ^ 1); c += 8 + 20; }
        else c += 10;
    }
    wr16(obj + 0x17C, rd16(obj + 0x17C) - 1);
    c += 16 + 16;
    if ((int16_t)(rd16(obj + 0x17C) - 0x9F) < 0) {
        cpu_charge_insn(c + 12 + 18);
        StriderShot(obj);
        c = 10;
    } else c += 10;
    cpu_charge_insn(c);
    StriderParts(obj);
}

/* (loc_3EACE) The flight's end, the next state, +$11C 0, -$50000 up, sound $4C and the dust,
 * +$17C $B. */
static void StriderFlyEnd(uint16_t obj)
{
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x11C, 0);
    wr32(obj + 0x4FC, 0xFFFB0000);
    cpu_charge_insn(16 + 16 + 24 + 4 + 20);
    QueueSoundUnless2(0x4C);
    cpu_charge_insn(18);
    StriderDust(obj);
    wr16(obj + 0x17C, 0xB);
    cpu_charge_insn(16);
    StriderFlyDown(obj);
}

/* $03EAF2. State $28, coming down ($3A00 a frame more, the body back 8 and the legs 1, from
 * the $18th frame forward 2 and the body 4 of that back) to y $1C0, then the stand. */
void StriderFlyDown(uint16_t obj)
{
    wr16(obj + 0x11C, rd16(obj + 0x11C) + 1);
    wr32(obj + 0x4FC, rd32(obj + 0x4FC) + 0x3A00);
    wr16(obj + 0x56, rd16(obj + 0x56) - 8);
    wr16(obj + 0x1DC, rd16(obj + 0x1DC) - 1);
    if ((int16_t)(rd16(obj + 0x11C) - 0x18) >= 0) {
        wr16(obj + 0x1DC, rd16(obj + 0x1DC) + 2);
        wr16(obj + 0x56, rd16(obj + 0x56) + 4);
    }
    if ((int16_t)(rd16(obj + 0x4F4) - 0x1C0) < 0) {
        StriderParts(obj);
        return;
    }
    StriderStandStart(obj);
}

/* $03EB5A. State $1C, the jump's flight, landed, the goal 2 the way faced and the stand.
 * While in the air, the hold's bit 1 asked (+$17E 2) once bit 1 of +$142 was set (and
 * cleared), the player's answer (bit 1 clear) ends it (+$17E 0), else the hold, $64 frames,
 * bits 0 and 2, at (+$130, +$134). */
void StriderJumpOver(uint16_t obj)
{
    if (!StriderFlight(obj)) {
        if (!rd16(obj + 0x54)) wr16(obj + 0x29C, rd16(obj + 0x29C) - 2);
        else wr16(obj + 0x29C, rd16(obj + 0x29C) + 2);
        StriderStandStart(obj);
        return;
    }
    if (!rd16(obj + 0x17E)) {
        int was = bit8(obj + 0x142, 1);
        clr8(obj + 0x142, 1);
        if (!was) return;
        set8(HOLD_FLAGS, 1);
        wr16(obj + 0x17E, 2);
    }
    int asked = bit8(HOLD_FLAGS, 1);
    clr8(HOLD_FLAGS, 1);
    if (!asked) {
        wr16(obj + 0x17E, 0);
        return;
    }
    wr16(HOLD_FRAMES, 0x64);
    set8(HOLD_FLAGS, 0);
    set8(HOLD_FLAGS, 2);
    wr16(HOLD_X, (uint16_t)(rd16(obj + 0x130) + 0));
    wr16(HOLD_Y, (uint16_t)(rd16(obj + 0x134) + 0));
}

/* (loc_3EBCA, in DeepStrider) The defeat, the spawn delay 4, the flash, the timer stopped,
 * every object harmless, state $1E, the legs' slots $CB00, the body $80, the angles, -$42000
 * up and -$12000 to the left (to the right before map x $880). Then this frame's rise. */
void StriderDefeatStart(uint16_t obj)
{
    wr16(v_spawnDelay, 4);
    wr8(v_flashFlags, 2);
    set8(v_timerStop, 0);
    ObjectsHarmless();
    wr16(obj + 4, 0x1E);
    wr16(obj + 0x48, 0xCB00);
    wr16(obj + 0x4A, 0xCB00);
    wr16(obj + 0x536, 0x80);
    wr16(obj + 0x1DC, 0x30);
    wr16(obj + 0x23C, 0x1E0);
    wr16(obj + 0x1DE, 0x20);
    wr16(obj + 0x23E, 0x1E0);
    wr32(obj + 0x4FC, 0xFFFBE000);
    wr32(obj + 0x4F8, 0xFFFEE000);
    if ((int16_t)(rd16(obj + 0xBC) - 0x880) < 0) wr32(obj + 0x4F8, (uint32_t)-(int32_t)rd32(obj + 0x4F8));
    StriderDefeatRise(obj);
}

/* $03EC2E. State $1E, the flash's line, the sparks, the body turning $10 a frame, up then down
 * ($2000 a frame more) to y $150, then both planes shaken by 4 and 2, -$12000 up again, sound
 * $4D and the dust. */
void StriderDefeatRise(uint16_t obj)
{
    FlashLine1();
    StriderDefeatSparks(obj);
    wr16(obj + 0x56, rd16(obj + 0x56) + 0x10);
    wr32(obj + 0x4FC, rd32(obj + 0x4FC) + 0x2000);
    if ((int32_t)rd32(obj + 0x4FC) < 0 || (int16_t)(rd16(obj + 0x4F4) - 0x150) < 0) {
        StriderParts(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, 2);
    wr32(obj + 0x4FC, 0xFFFEE000);
    QueueSoundUnless2(0x4D);
    StriderDust(obj);
    StriderDefeatFall(obj);
}

/* $03EC7A. State $20, the flash's line, turning, falling to y $180, then the boss at the
 * goal's x, +$48 $30 frames, hidden but for bit 8 of +2, not started, the objects cleared. */
void StriderDefeatFall(uint16_t obj)
{
    FlashLine1();
    wr16(obj + 0x56, rd16(obj + 0x56) + 0x10);
    wr32(obj + 0x4FC, rd32(obj + 0x4FC) + 0x2000);
    if ((int16_t)(rd16(obj + 0x4F4) - 0x180) < 0) {
        StriderParts(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x10, rd16(obj + 0x4F0));
    wr16(obj + 0x48, 0x30);
    wr16(obj + 2, 0x100);
    wr16(obj + 8, 0);
    StriderClearObjects();
    StriderDefeatWait(obj);
}

/* $03ECB6. State $22, the flash's line for +$48 frames, then $40 more, both planes shaken by
 * 8 and 4, and the slots after the boss made sparks (Spark1A8, the mapping $E953C) at its x
 * and y $150, rising -$80000 to -$8000 by $8000, sound $30 each. */
void StriderDefeatWait(uint16_t obj)
{
    FlashLine1();
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) >= 0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x48, 0x40);
    wr16(v_shakeLevelA, 8);
    wr16(v_shakeLevelB, 4);
    uint16_t slot = obj, x = rd16(obj + 0x10);
    uint32_t vy = 0xFFF80000;
    do {
        slot += 0x60;
        QueueSoundUnless2(0x30);
        Spark1A8(slot);
        wr32(slot + 8, 0xE953C);
        wr32(slot + 0x1C, vy);
        wr16(slot + 0x14, 0x150);
        wr16(slot + 0x10, x);
        vy += 0x8000;
    } while ((int32_t)vy < 0);
    StriderDefeatGone(obj);
}

/* $03ED18. State $24, after +$48 frames the boss is gone (bit 4 of the byte at +2). */
void StriderDefeatGone(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) >= 0) return;
    set8(obj + 2, 4);
}
