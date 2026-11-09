/* Stage 3's boss (types $24 and $F0, from $C620), a long-necked body that stands at the arena's
 * right, swaying its neck (five joints from $C980 along sines the game scales into $9400 and
 * $9500, the neck's angles in a history at $9A00) and two arms (the pieces from $C800 and
 * $C8C0), bending the background's rows with the H-scroll table, blowing bubbles (type $98)
 * and, at the end of a swing, scattering shards (type $35C). Alien Soldier's instructions,
 * routine by routine. */
#include "game.h"

#define SINE 0x01B514u
#define JOINT_SINES_Y 0x9400u       /* longs by angle, the neck's scaled sines (ScaledSines) */
#define JOINT_SINES_X 0x9500u
#define NECK_HISTORY 0x9A00u        /* 5 words, the neck's angles, the latest first */
#define HSCROLL 0xE400u             /* the H-scroll table, plane A's word at +2, every 4 */
#define VSCROLL 0xEC00u             /* the V-scroll table */
#define ARM_ARTS 0x036FCEu          /* 4 longs, an arm piece's arts by angle */
#define PART_LIST 0x0366BCu         /* 5 (slot, attribute, art, size), the body's still parts */
#define SHARD_LIST 0x037416u        /* 4 (attribute, art, size, damage) */
#define SHARD_FLIPS 0x01C972u       /* 4 words, a shard's flip bits by its turn */
#define BOSS_SLOT 0xDB20u

/* $037048. The scroll tables for the body, plane A's H-scroll entries from line $20 to -$80,
 * the body's y its base (+$74) less $3A, lower by a negative +$50, its x +$70 plus +$4C, the
 * raster word $9E02 23 less the base, the lines from the base's down the shift +$70 less $A8,
 * the lines above it up to the head's sloping from there to the head's x less $A8 (a
 * division), and the rest the head's, plane A's V-scroll -$30 less the body's y, +$4A the
 * body's y less $80. */
void LongneckScroll(uint16_t obj)
{
    for (uint16_t i = 0; i < 0xC0; i++) wr16((uint16_t)(HSCROLL + 0x82 + 4 * i), 0xFF80);
    uint16_t d = rd16(O(obj, 0x50));
    if ((int16_t)d >= 0) d = 0;
    d = (uint16_t)(d + rd16(O(obj, 0x74)) - 0x3A);
    wr16(O(obj, 0x14), d);
    wr16(O(obj, 0x10), (uint16_t)(rd16(O(obj, 0x70)) + rd16(O(obj, 0x4C))));
    wr16(0x9E02, (uint16_t)(23 - rd16(O(obj, 0x74))));
    uint32_t shift = (uint16_t)(rd16(O(obj, 0x70)) - 0xA8);
    uint16_t at = (uint16_t)(((rd16(O(obj, 0x74)) - 0x80) << 2) + HSCROLL + 2);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | at;   /* d2, the first entry's address */
    for (int i = 0; i < 51; i++) {
        wr16(at, (uint16_t)shift);
        at = O(at, -4);
    }
    int16_t rows = (int16_t)(rd16(O(obj, 0x74)) - rd16(O(obj, 0x14)) - 0x38);
    int32_t dx = (int32_t)(int16_t)(rd16(O(obj, 0x10)) - rd16(O(obj, 0x70))) << 4;
    int32_t q = dx / rows;
    uint32_t step;
    if (q == (int16_t)q) step = (uint32_t)(((int32_t)q << 16) >> 4);
    else step = (uint32_t)(((int32_t)(uint32_t)((uint32_t)dx << 16)) >> 4);   /* divs.w's overflow, d1 as it was */
    for (int i = 0; i < rows; i++) {
        wr16(at, (uint16_t)shift);
        at = O(at, -4);
        shift = (shift << 16) | (shift >> 16);
        shift += step;
        shift = (shift << 16) | (shift >> 16);
    }
    wr16(VSCROLL + 2, (uint16_t)(-48 - rd16(O(obj, 0x14))));
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x14)) - 0x80));
    uint16_t head = (uint16_t)(rd16(O(obj, 0x10)) - 0xA8);
    for (int i = 0; i < 70; i++) {
        wr16(at, head);
        at = O(at, -4);
    }
}

/* $036DD0. The arms, their angles (+$228, +$22A) wandering by random steps between $60 and
 * $E0, and $E0 and $1A8 (the ways in +$22C), the arm pieces at 32 and 64 times the sines from
 * the body's x plus 5 and y less $20, the second arm from the first's end, their arts by the
 * angle (a flipped attribute past the half), the neck's angle into its history, the neck's
 * joints along the scaled sines of the history's angles times their rank, from the base
 * (+$70 less $2C plus the neck's reach, +$74 less $14), no lower than y $144, hidden (+$E
 * bit 7) past the reach. */
void LongneckArms(uint16_t obj)
{
    uint16_t step = (uint16_t)((rd8(v_random) & 0xF) + 1), a = rd16(O(obj, 0x228));
    if (!bit8(O(obj, 0x22C), 0)) {
        a = (uint16_t)(a + step) & 0x1FE;
        if ((int16_t)(a - 0xE0) >= 0) wr8(O(obj, 0x22C), rd8(O(obj, 0x22C)) ^ 1);
    } else {
        a = (uint16_t)(a - step) & 0x1FE;
        if ((int16_t)(a - 0x60) < 0) wr8(O(obj, 0x22C), rd8(O(obj, 0x22C)) ^ 1);
    }
    wr16(O(obj, 0x228), a);
    step = (uint16_t)((rd8(v_random + 1) & 0xF) + 3);
    a = rd16(O(obj, 0x22A));
    if (!bit8(O(obj, 0x22C), 1)) {
        a = (uint16_t)(a + step) & 0x1FE;
        if ((int16_t)(a - 0x1A8) >= 0) wr8(O(obj, 0x22C), rd8(O(obj, 0x22C)) ^ 2);
    } else {
        a = (uint16_t)(a - step) & 0x1FE;
        if ((int16_t)(a - 0xE0) < 0) wr8(O(obj, 0x22C), rd8(O(obj, 0x22C)) ^ 2);
    }
    wr16(O(obj, 0x22A), a);
    wr16(O(obj, 0x1EE), 0xD300);
    wr16(O(obj, 0x2AE), 0xD300);
    uint32_t x0 = (uint32_t)(uint16_t)(rd16(O(obj, 0x10)) + 5) << 16;
    uint32_t y0 = (uint32_t)(uint16_t)(rd16(O(obj, 0x14)) - 0x20) << 16;
    a = rd16(O(obj, 0x228)) & 0x1FE;
    int32_t sy = (int16_t)rom16(SINE + a - 0x80), sx = (int16_t)rom16(SINE + a);
    uint16_t k = (uint16_t)(a + 0x10) & 0x1E0;
    if ((int16_t)(k - 0x100) >= 0) wr16(O(obj, 0x1EE), 0xCB00);
    wr32(O(obj, 0x1E8), rom32(ARM_ARTS + ((k & 0xE0) >> 3)));
    sy <<= 5;
    sx <<= 5;
    uint32_t y1 = (uint32_t)(sy << 1), x1 = (uint32_t)(sx << 1);
    wr32(O(obj, 0x1F4), (uint32_t)sy + y0);
    wr32(O(obj, 0x1F0), (uint32_t)sx + x0);
    y1 += y0;
    x1 += x0;
    wr32(O(obj, 0x254), y1);
    wr32(O(obj, 0x250), x1);
    a = rd16(O(obj, 0x22A)) & 0x1FE;
    sy = (int16_t)rom16(SINE + a - 0x80);
    sx = (int16_t)rom16(SINE + a);
    k = (uint16_t)(a + 0x10) & 0x1E0;
    if ((int16_t)(k - 0x100) >= 0) wr16(O(obj, 0x2AE), 0xCB00);
    wr32(O(obj, 0x2A8), rom32(ARM_ARTS + ((k & 0xE0) >> 3)));
    sy <<= 5;
    sx <<= 5;
    wr32(O(obj, 0x2B4), (uint32_t)sy + y1);
    wr32(O(obj, 0x2B0), (uint32_t)sx + x1);
    wr32(O(obj, 0x314), (uint32_t)(sy << 1) + y1);
    wr32(O(obj, 0x310), (uint32_t)(sx << 1) + x1);
    uint16_t ang = rd16(O(obj, 0x170));
    for (uint16_t i = 0; i < 5; i++) {
        uint16_t next = rd16((uint16_t)(NECK_HISTORY + 2 * i));
        wr16((uint16_t)(NECK_HISTORY + 2 * i), ang);
        ang = next;
    }
    uint16_t base = 0xC980;
    uint32_t bx = rd32(O(obj, 0x70)) - ((uint32_t)0x2C << 16), by = rd32(O(obj, 0x74)) - ((uint32_t)0x14 << 16);
    bx += rd32(O(obj, 0x16C));
    wr32(O(base, 0x10), bx);
    wr32(O(base, 0x14), by);
    uint16_t before = base, joint = 0xC9E0, rank = 11;
    uint32_t px = 0;
    for (uint16_t i = 0; i < 5; i++) {
        uint16_t t = (uint16_t)((uint16_t)((int16_t)rd16((uint16_t)(NECK_HISTORY + 2 * i)) * (int16_t)(i + 1)) + 0x200) & 0x3FC;
        uint32_t py = rd32((uint16_t)(JOINT_SINES_Y + t)) + rd32(O(before, 0x14));
        px = rd32((uint16_t)(JOINT_SINES_X + t)) + rd32(O(before, 0x10));
        wr32(O(joint, 0x14), py);
        wr32(O(joint, 0x10), px);
        if ((int16_t)(rd16(O(joint, 0x14)) - 0x144) >= 0) wr16(O(joint, 0x14), 0x144);
        set8(O(joint, 0xE), 7);
        if ((int16_t)(rank - rd16(O(obj, 0x16C))) < 0) clr8(O(joint, 0xE), 7);
        before = joint;
        joint = O(joint, 0x60);
        rank = (uint16_t)(rank + 0x10);
    }
    reg_d2 = px;
}

/* $036CB0. The body, the bubbles' mouth ($CBC0) $28 right and $28 above the first part, the
 * bob (+$54 a speed, +$50 its sum), the speed gaining $1400 (or $C000 charging, +$5C 6) until
 * the sum is 0 or over, then down again at -1.5 (or -4.5) with +$7C -2 (or -1.75), bit 0 of
 * +$5E for that frame and sound $B9, the jaw and eye parts jittering about the body, the
 * mouth's opening (+$16A) wandering 0-4, then the arms. */
void LongneckBody(uint16_t obj)
{
    uint16_t mouth = 0xCBC0, part = 0xC680;
    wr16(O(mouth, 0x10), (uint16_t)(rd16(O(part, 0x10)) + 0x28));
    wr16(O(mouth, 0x14), (uint16_t)(rd16(O(part, 0x14)) - 0x28));
    uint32_t gain = 0x1400, down = 0xFFFE8000, fall = 0xFFFE0000;
    if (rd16(O(obj, 0x5C)) == 6) {
        gain = 0xC000;
        down = 0xFFFB8000;
        fall = 0xFFFE4000;
    }
    clr8(O(obj, 0x5E), 0);
    uint32_t v = rd32(O(obj, 0x54)) + gain, sum = rd32(O(obj, 0x50));
    if ((int32_t)sum >= 0) {
        v = down;
        sum = 0;
        wr32(O(obj, 0x7C), fall);
        set8(O(obj, 0x5E), 0);
        QueueSoundUnless2(0xB9);
    }
    sum += v;
    wr32(O(obj, 0x54), v);
    wr32(O(obj, 0x50), sum);
    uint16_t x = (uint16_t)(rd16(O(obj, 0x10)) - 5), y = (uint16_t)(rd16(O(obj, 0x14)) - 0x33);
    x = (uint16_t)(x + (rd8(v_random) & 3));
    if (!bit8(v_gameFrames + 1, 4)) y = (uint16_t)(y + 1);
    wr16(O(obj, 0xD0), x);
    wr16(O(obj, 0xD4), y);
    x = (uint16_t)(rd16(O(obj, 0x10)) - 0xD);
    y = (uint16_t)(rd16(O(obj, 0x14)) - 0x27);
    uint16_t jaw = y;
    if (!bit8(v_gameFrames + 1, 2)) y = (uint16_t)(y + 1);
    wr16(O(obj, 0x190), x);
    if (bit8(v_gameFrames + 1, 3)) x = (uint16_t)(x + 2);
    wr16(O(obj, 0x130), x);
    wr16(O(obj, 0x194), y);
    uint16_t d = (uint16_t)(rd8(v_random) & 3), open = rd16(O(obj, 0x16A));
    if (!rd16(O(obj, 0x168))) {
        open = (uint16_t)(open - d);
        if ((int16_t)open < 0) {
            open = 0;
            wr16(O(obj, 0x168), (uint16_t)(rd16(O(obj, 0x168)) + 1));
        }
    } else {
        open = (uint16_t)(open + d);
        if ((int16_t)(open - 4) >= 0) {
            open = 4;
            wr16(O(obj, 0x168), 0);
        }
    }
    wr16(O(obj, 0x16A), open);
    wr16(O(obj, 0x134), (uint16_t)(open + jaw + 4));
    LongneckArms(obj);
}

/* $036A2A. The drift of the body by +$5C (the table at $36A3A from $36A44). */
void LongneckDrift(uint16_t obj)
{
    uint16_t k = rd16(O(obj, 0x5C));
    call_object(0x036A44u + (uint32_t)(int32_t)(int16_t)rom16(0x036A3Au + k), obj);
}

/* $036A5A. The drift right, 1 a frame on a bob's bottom frame, $D000 more while falling, less
 * while rising (+$4C). */
void LongneckDriftRight(uint16_t obj)
{
    if (bit8(O(obj, 0x5E), 0)) wr32(O(obj, 0x4C), 0x10000);
    if ((int16_t)rd16(O(obj, 0x54)) >= 0) { wr32(O(obj, 0x4C), rd32(O(obj, 0x4C)) + 0xD000); return; }
    wr32(O(obj, 0x4C), rd32(O(obj, 0x4C)) - 0xD000);
}

/* $036A84. The drift left, the other way. */
void LongneckDriftLeft(uint16_t obj)
{
    if (bit8(O(obj, 0x5E), 0)) wr32(O(obj, 0x4C), 0xFFFF0000);
    if ((int16_t)rd16(O(obj, 0x54)) < 0) { wr32(O(obj, 0x4C), rd32(O(obj, 0x4C)) + 0xD000); return; }
    wr32(O(obj, 0x4C), rd32(O(obj, 0x4C)) - 0xD000);
}

/* $036A44. Drifts 0 and 6, on a bob's bottom frame the way (+$5E bit 1) turns, then right or
 * left by it. */
void LongneckDriftTurn(uint16_t obj)
{
    if (bit8(O(obj, 0x5E), 0)) wr8(O(obj, 0x5E), rd8(O(obj, 0x5E)) ^ 2);
    if (bit8(O(obj, 0x5E), 1)) { LongneckDriftLeft(obj); return; }
    LongneckDriftRight(obj);
}

/* $036AAC. Drift 8, none. */
void LongneckDriftNone(uint16_t obj)
{
    (void)obj;
}

/* loc_36B24, the neck's angle (+$170) swung by `step` the way +$17C says within $20-$1FE or
 * $1FF-$3FE, turning (after `wait` frames, +$17E then `next`) at the ends. d2, $3FF */
static void neck_swing(uint16_t obj, uint16_t step, uint16_t wait, uint16_t next)
{
    uint16_t a = rd16(O(obj, 0x170));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0x3FF;
    if (!rd16(O(obj, 0x17C))) {
        a = (uint16_t)(a + step) & 0x3FF;
        if ((int16_t)(a - 0x1FF) < 0 && (int16_t)(a - 0x20) >= 0 && (int16_t)wait < 0) {
            wr16(O(obj, 0x17C), (uint16_t)(rd16(O(obj, 0x17C)) + 1));
            wr16(O(obj, 0x17E), next);
        }
    } else {
        a = (uint16_t)(a - step) & 0x3FF;
        if ((int16_t)(a - 0x1FF) >= 0 && (int16_t)(a - 0x3FF) < 0) {
            wr16(O(obj, 0x17C), 0);
            wr16(O(obj, 0x17E), next);
        }
    }
    wr16(O(obj, 0x170), a);
}

/* $036AF2. Neck 2, the reach out by $3800 a frame more to $C, then back at -1.75, the angle
 * swung by 4 or 5, turning after random waits of up to $1F. */
void LongneckNeckSway(uint16_t obj)
{
    wr32(O(obj, 0x178), rd32(O(obj, 0x178)) + 0x3800);
    if ((int16_t)(rd16(O(obj, 0x16C)) - 0xC) >= 0) wr32(O(obj, 0x178), 0xFFFE4000);
    wr16(O(obj, 0x17E), (uint16_t)(rd16(O(obj, 0x17E)) - 1));
    uint16_t wait = rd16(O(obj, 0x17E)), next = (uint16_t)(rd8(v_random) & 0x1F);
    neck_swing(obj, (uint16_t)((rd16(v_random) & 1) + 4), wait, next);
}

/* $036AE2. Neck 0, the reach still, the way and wait 0, neck 2 at once. */
void LongneckNeckStart(uint16_t obj)
{
    wr16(O(obj, 0x174), (uint16_t)(rd16(O(obj, 0x174)) + 2));
    wr32(O(obj, 0x178), 0);
    wr16(O(obj, 0x17C), 0);
    wr16(O(obj, 0x17E), 0);
    LongneckNeckSway(obj);
}

/* $036B7A. Neck 6, the reach out $4000 a frame faster, the angle to 0 by 8 (the near way),
 * at a reach of $40, held there, neck 8. */
void LongneckNeckRaise(uint16_t obj)
{
    wr32(O(obj, 0x178), rd32(O(obj, 0x178)) + 0x4000);
    uint16_t a = rd16(O(obj, 0x170));
    if (a) {
        uint16_t d = (int16_t)(a - 0x1FF) >= 0 ? 8 : 0xFFF8;
        wr16(O(obj, 0x170), (uint16_t)(a + d) & 0x3F8);
    }
    if ((int16_t)(rd16(O(obj, 0x16C)) - 0x40) < 0) return;
    wr16(O(obj, 0x16C), 0x40);
    wr16(O(obj, 0x174), (uint16_t)(rd16(O(obj, 0x174)) + 2));
}

/* $036B6E. Neck 4, the way and wait 0, neck 6 at once. */
void LongneckNeckRaiseStart(uint16_t obj)
{
    wr16(O(obj, 0x174), (uint16_t)(rd16(O(obj, 0x174)) + 2));
    wr16(O(obj, 0x17C), 0);
    wr16(O(obj, 0x17E), 0);
    LongneckNeckRaise(obj);
}

/* $036BB0. Neck 8, a peck, the angle on by 4 while the wait (+$17E, counting down) is under
 * $7A going down, back by 4 (on again under $52) going up, the reach's speed up by $3800 a
 * frame, at a reach of $40, held, the speed -5.5, the angle 0, the wait $80, the way
 * toggled. d2, the wait. */
void LongneckNeckPeck(uint16_t obj)
{
    uint16_t wait = (uint16_t)(rd16(O(obj, 0x17E)) - 1), a = rd16(O(obj, 0x170));
    uint32_t v = rd32(O(obj, 0x178));
    if ((int32_t)v < 0) {
        if ((int16_t)(wait - 0x7A) < 0) a = (uint16_t)(a + 4);
    } else {
        a = (uint16_t)(a - 4);
        if ((int16_t)(wait - 0x52) < 0) a = (uint16_t)(a + 4);
    }
    v += 0x3800;
    if ((int16_t)(rd16(O(obj, 0x16C)) - 0x40) >= 0) {
        wr16(O(obj, 0x16C), 0x40);
        v = 0xFFFA8000;
        a = 0;
        wait = 0x80;
        wr16(O(obj, 0x17C), rd16(O(obj, 0x17C)) ^ 1);
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | wait;
    wr32(O(obj, 0x178), v);
    wr16(O(obj, 0x170), a);
    wr16(O(obj, 0x17E), wait);
}

/* $036C16. Neck $C, the reach out by $6000 a frame more to $10, then back at -3.25, the angle
 * swung by 8-11, turning after random waits of up to 7. */
void LongneckNeckThrash(uint16_t obj)
{
    wr32(O(obj, 0x178), rd32(O(obj, 0x178)) + 0x6000);
    if ((int16_t)(rd16(O(obj, 0x16C)) - 0x10) >= 0) wr32(O(obj, 0x178), 0xFFFCC000);
    wr16(O(obj, 0x17E), (uint16_t)(rd16(O(obj, 0x17E)) - 1));
    uint16_t wait = rd16(O(obj, 0x17E)), next = (uint16_t)(rd8(v_random) & 7);
    neck_swing(obj, (uint16_t)((rd16(v_random) & 3) + 8), wait, next);
}

/* $036C0A. Neck $A, the way and wait 0, neck $C at once. */
void LongneckNeckThrashStart(uint16_t obj)
{
    wr16(O(obj, 0x174), (uint16_t)(rd16(O(obj, 0x174)) + 2));
    wr16(O(obj, 0x17C), 0);
    wr16(O(obj, 0x17E), 0);
    LongneckNeckThrash(obj);
}

/* $036C54. Neck $10, the reach's speed down $3000 a frame, the angle on by 4 to $110, then
 * back by $10 to $3A0, plane A shaken (8), sound $A1, the shards, the counter down $12C, and
 * neck 0 at once. */
void LongneckNeckSwing(uint16_t obj)
{
    wr32(O(obj, 0x178), rd32(O(obj, 0x178)) - 0x3000);
    if (!rd16(O(obj, 0x17C))) {
        wr16(O(obj, 0x170), (uint16_t)(rd16(O(obj, 0x170)) + 4) & 0x3FC);
        if (rd16(O(obj, 0x170)) == 0x110) wr16(O(obj, 0x17C), (uint16_t)(rd16(O(obj, 0x17C)) + 1));
        return;
    }
    wr16(O(obj, 0x170), (uint16_t)(rd16(O(obj, 0x170)) - 0x10) & 0x3F0);
    if (rd16(O(obj, 0x170)) != 0x3A0) return;
    wr16(v_shakeLevelA, 8);
    QueueSoundUnless2(0xA1);
    LongneckShards(obj);
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0x12C));
    wr16(O(obj, 0x174), 0);
    LongneckNeckStart(obj);
}

/* $036C4C. Neck $E, the way 0, neck $10 at once. */
void LongneckNeckSwingStart(uint16_t obj)
{
    wr16(O(obj, 0x174), (uint16_t)(rd16(O(obj, 0x174)) + 2));
    wr16(O(obj, 0x17C), 0);
    LongneckNeckSwing(obj);
}

/* $036A1A. The frame, the scroll, the body and arms, the drift, the neck's reach (+$16C) by
 * its speed (+$178), never under 0, the neck's state (+$174, the table at $36AD0 from
 * $36AE2). */
void LongneckFrame(uint16_t obj)
{
    LongneckScroll(obj);
    LongneckBody(obj);
    LongneckDrift(obj);
    wr32(O(obj, 0x16C), rd32(O(obj, 0x16C)) + rd32(O(obj, 0x178)));
    if ((int16_t)rd16(O(obj, 0x16C)) < 0) wr32(O(obj, 0x16C), 0);
    uint16_t k = rd16(O(obj, 0x174));
    call_object(0x036AE2u + (uint32_t)(int32_t)(int16_t)rom16(0x036AD0u + k), obj);
}

/* $0371E8. Every $20 frames, a bubble (type $98) in a free slot of the 8 from $D700 (of 4 on
 * the easiest difficulty, unseen) from the body's mouth (8 left, $24 up), its life $60-$15F. */
void LongneckBubbles(uint16_t obj)
{
    (void)obj;
    if (rd16(v_gameFrames) & 0x1F) return;
    uint16_t slot = 0xD700, type;
    if (!rd16(v_difficulty)) {
        if (!FreeSlot4(&slot, &type)) return;
    } else {
        if (!FreeSlot8(&slot, &type)) return;
    }
    wr16(slot, 0x98);
    wr16(O(slot, 2), 0x8D80);
    wr16(O(slot, 0x24), 0);
    wr16(O(slot, 0xE), 0xE3E8);
    wr16(O(slot, 8), 0xA00);
    wr16(O(slot, 0xA), 0xF4F4);
    wr8(O(slot, 0x20), 8);
    wr8(O(slot, 0x21), 0x84);
    wr32(O(slot, 0x28), 0xF808F808);
    wr16(O(slot, 0x10), (uint16_t)(rd16(0xC630) - 8));
    wr16(O(slot, 0x14), (uint16_t)(rd16(0xC634) - 0x24));
    uint16_t life = (uint16_t)((rd16(v_random) & 0xFF) + 0x60);
    wr16(O(slot, 0x48), life);
    wr16(O(slot, 0x4A), life);
}

/* $037370. Four shards (type $35C) from the last neck joint's x less $20 to plus $20, each its
 * attribute, art, size and damage from SHARD_LIST, off at 16 times the sines of a random
 * angle about $160. d2, the last x speed. */
void LongneckShards(uint16_t obj)
{
    uint16_t dx = 0xFFE0;
    uint32_t vx = 0;
    for (uint16_t i = 0; i < 4; i++) {
        uint16_t slot, type;
        if (!FreeSlot28Down(&slot, &type)) return;
        wr16(slot, 0x35C);
        wr16(O(slot, 2), 0x8D00);
        wr16(O(slot, 0x10), (uint16_t)(dx + rd16(O(obj, 0x430))));
        dx = (uint16_t)(dx + 0x20);
        wr16(O(slot, 0x14), rd16(O(obj, 0x434)));
        wr8(O(slot, 0x21), 0xC0);
        wr8(O(slot, 0x23), 0x10);
        wr32(O(slot, 0x2C), 0xF808F808);
        wr32(O(slot, 0x28), 0xF010F010);
        wr16(O(slot, 0xE), rom16(SHARD_LIST + 8 * i));
        wr16(O(slot, 8), rom16(SHARD_LIST + 2 + 8 * i));
        wr16(O(slot, 0xA), rom16(SHARD_LIST + 4 + 8 * i));
        wr16(O(slot, 0x26), rom16(SHARD_LIST + 6 + 8 * i));
        uint16_t a = (uint16_t)((rd16(v_random) & 0x3E) - 0x20 + 0x160);
        wr32(O(slot, 0x1C), (uint32_t)((int32_t)(int16_t)rom16(SINE + a - 0x80) << 4));
        vx = (uint32_t)((int32_t)(int16_t)rom16(SINE + a) << 4);
        wr32(O(slot, 0x18), vx);
        Random();
    }
    reg_d2 = vx;
}

/* $036FEE. Plane A shaken (3), a piece of debris (SpawnDebris, SpawnEffect58) falling from -6
 * a frame at a random spot about the body, a random x speed. */
void LongneckDebris(uint16_t obj)
{
    wr16(v_shakeLevelA, 3);
    uint32_t a0, a1;
    if (!SpawnDebris(&a0, &a1)) return;
    uint16_t piece = (uint16_t)a0;
    SpawnEffect58(piece, a1);
    wr8(O(piece, 0x20), 0);
    wr16(O(piece, 0x1C), 0xFFFA);
    wr16(O(piece, 0x1E), rd16(v_random + 2));
    uint16_t x = (uint16_t)((rd8(v_random) & 0x3F) - 0x24), y = (uint16_t)((rd8(v_random + 1) & 0x1F) - 0x24);
    wr16(O(piece, 0x10), (uint16_t)(x + rd16(O(obj, 0x10))));
    wr16(O(piece, 0x14), (uint16_t)(y + rd16(O(obj, 0x14))));
    wr32(O(piece, 0x18), (uint32_t)((int32_t)(int16_t)rd16(v_random) << 2));
}

/* $03694C. State $1E, dying, the neck thrashing (neck $A) once its reach is under 6, until
 * it is in neck $C on a bob's bottom frame, charging (+$5C 6), $C0 frames (state $20). The
 * flash, debris, the frame. */
void LongneckDying(uint16_t obj)
{
    if (rd16(O(obj, 0x174)) != 0xC) {
        if ((int16_t)(rd16(O(obj, 0x16C)) - 6) < 0) wr16(O(obj, 0x174), 0xA);
    }
    if (bit8(O(obj, 0x5E), 0) && rd16(O(obj, 0x174)) == 0xC) {
        wr16(O(obj, 0x5C), 6);
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 0x5A), 0xC0);
    }
    LongneckDeathFrame(obj);
}

/* $036982. The death's frame, the flash, debris, the frame. */
void LongneckDeathFrame(uint16_t obj)
{
    FlashLine1();
    LongneckDebris(obj);
    LongneckFrame(obj);
}

/* loc_36930, dead, the flash's bit 1, every object harmless, state $1E, the reach still,
 * v_spawnDelay 4, and the dying frame */
static void longneck_die(uint16_t obj)
{
    wr8(v_flashFlags, 2);
    ObjectsHarmless();
    wr16(O(obj, 4), 0x1E);
    wr32(O(obj, 0x78), 0);
    wr16(v_spawnDelay, 4);
    LongneckDying(obj);
}

/* $03641A. Types $24 and $F0, plane A's V-scroll word to plane B's. Set up and shown, dead
 * (v_bossHealth 0, no flash under way), the timer stopped and the death, else the colours'
 * flash, +$49 0, its arena x (+$58), the base falling (+$7C) to y $150, where plane A shakes
 * (1) if still. Then its state (the table at $3649A from $364C2). */
void Longneck(uint16_t obj)
{
    wr16(VSCROLL + 4, rd16(VSCROLL + 2));
    if (rd16(O(obj, 4)) && rd16(O(obj, 6))) {
        if (!bit8(v_flashFlags, 2) && !bit8(v_flashFlags, 1) && !rd16(v_bossHealth)) {
            set8(v_timerStop, 0);
            longneck_die(obj);
            return;
        }
        FlashColoursDefault();
        wr8(O(obj, 0x49), 0);
        wr16(O(obj, 0x58), (uint16_t)(rd16(v_camX) + rd16(O(obj, 0x10))));
        wr32(O(obj, 0x7C), rd32(O(obj, 0x7C)) + 0x6000);
        if ((int32_t)rd32(O(obj, 0x7C)) >= 0 && (int16_t)(rd16(O(obj, 0x74)) - 0x150) >= 0) {
            wr32(O(obj, 0x7C), 0);
            wr16(O(obj, 0x74), 0x150);
            if (!rd16(v_shakeLevelA)) wr16(v_shakeLevelA, 1);
        }
    }
    BossState(obj, 0x03649A, 0x0364C2);
}

/* $0364C2. State 0, shown (+6), the screen at $364F4 to draw, $14 rows from (0, 0), every
 * object but types $24 and $134 cleared. */
void LongneckInit(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 6), (uint16_t)(rd16(O(obj, 6)) + 1));
    wr32(v_rowPlane, 0x364F4);
    wr16(v_rowX, 0);
    wr16(v_rowY, 0);
    wr16(v_rowCount, 0x13);
    ClearObjectsBut(0x24, 0x134);
}

/* $036504. State 2, a row a frame, drawn, the jobs at $36532 and the neck's sines scaled by
 * 16 into $9400. */
void LongneckRows(uint16_t obj)
{
    if (!DrawNextRow()) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    uint32_t list = 0x36532;
    NextJob(&list);
    ScaledSines(16, 0xFFFF9400u, obj);
}

/* $036544. State 4, once no job runs, the map at $36562 by columns, plane B's x $80. */
void LongneckMap(uint16_t obj)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    DrawChunksByColumn(0x36562);
    wr16(v_camBX, 0x80);
}

/* $036578. State 6, state $14 with neck 4, the stage's step on, the H-interrupt effect $24,
 * the scroll layout $A, plane B by columns, 8 frames' wait, drift 2 leftwards, the body at
 * ($258, $150) with its base there, the head's part ($C680) and the still parts from
 * PART_LIST, the eyes and jaws, the five neck joints from $C980 (+$20 48 down by 4), the
 * mouth at $CBC0, the boxes from $1BA9E, the arms and the scroll. */
void LongneckSetup(uint16_t obj)
{
    wr16(O(obj, 4), 0x14);
    wr16(O(obj, 0x174), 4);
    wr16(v_stageStep, (uint16_t)(rd16(v_stageStep) + 2));
    wr16(v_hintEffect, 0x24);
    wr16(v_hintState, 0);
    wr16(v_scrollLayout, 0xA);
    wr8(v_scrollModeB, 3);
    wr16(O(obj, 0x5A), 8);
    wr16(O(obj, 0x5C), 2);
    set8(O(obj, 0x5E), 1);
    wr16(O(obj, 0x10), 0x258);
    wr16(O(obj, 0x70), 0x258);
    wr16(O(obj, 0x14), 0x150);
    wr16(O(obj, 0x74), 0x150);
    wr16(O(obj, 2), 0xC180);
    wr16(O(obj, 0xE), 0xCB00);
    wr32(O(obj, 8), 0x366E4);
    wr8(O(obj, 0x20), 0x30);
    wr16(O(obj, 0x60), 0x10);
    wr16(O(obj, 0x62), 0xCD80);
    wr16(O(obj, 0x6E), 0xCB00);
    wr32(O(obj, 0x68), 0x366F0);
    wr8(O(obj, 0x80), 0x30);
    for (uint16_t i = 0; i < 5; i++) {
        uint32_t e = PART_LIST + 8 * i;
        uint16_t part = rom16(e);
        wr16(part, 0x10);
        wr16(O(part, 2), 0x8080);
        wr8(O(part, 0x20), 0x80);
        wr16(O(part, 0xE), rom16(e + 2));
        wr16(O(part, 8), rom16(e + 4));
        wr16(O(part, 0xA), rom16(e + 6));
    }
    wr8(O(obj, 0x260), 0x20);
    wr8(O(obj, 0x320), 0x20);
    wr16(O(obj, 0x1E0), 0x10);
    wr16(O(obj, 0x1E2), 0xC080);
    wr8(O(obj, 0x200), 0x28);
    wr16(O(obj, 0x2A0), 0x10);
    wr16(O(obj, 0x2A2), 0xC080);
    wr8(O(obj, 0x2C0), 0x24);
    uint16_t joint = 0xC980, depth = 48;
    for (int i = 0; i < 6; i++) {
        wr16(joint, 0x10);
        wr16(O(joint, 2), 0x8080);
        wr8(O(joint, 0x20), (uint8_t)depth);
        wr16(O(joint, 0xE), 0x639E);
        wr16(O(joint, 8), 0xA00);
        wr16(O(joint, 0xA), 0xF4F4);
        joint = O(joint, 0x60);
        depth = (uint16_t)(depth - 4);
    }
    wr16(O(obj, 0x54E), 0x63A7);
    wr16(O(obj, 0x548), 0xF00);
    wr16(O(obj, 0x54A), 0xF0F0);
    wr16(0xCBC0, 0x10);
    ObjectsBoxes(0x1BA9E);
    LongneckArms(obj);
    LongneckScroll(obj);
}

/* loc_3673C, a move chosen, the next wait 1-8, neck 4, towards the player (right of it and
 * past arena x $1C08, left, state $C, drift 2, the base falling at -1.75, else right, state
 * $10, drift 4, falling at 1.5) */
static void longneck_choose(uint16_t obj)
{
    uint16_t dx, dy;
    uint32_t one;
    PlayerDistance(obj, &dx, &dy, &one);
    wr16(O(obj, 0x5A), (uint16_t)((rd16(v_random) & 7) + 1));
    wr16(O(obj, 0x174), 4);
    if ((int16_t)dx < 0 && (int16_t)(rd16(O(obj, 0x58)) - 0x1C08) >= 0) {
        wr16(O(obj, 4), 0xC);
        wr16(O(obj, 0x5C), 2);
        wr32(O(obj, 0x78), 0xFFFE4000);
        set8(O(obj, 0x5E), 1);
        return;
    }
    wr16(O(obj, 4), 0x10);
    wr16(O(obj, 0x5C), 4);
    wr32(O(obj, 0x78), 0x18000);
    clr8(O(obj, 0x5E), 1);
}

/* loc_3679A, the rest (state 8), no drift, the wait ($1E0 less the counter) / 16 plus 1 */
static void longneck_rest(uint16_t obj)
{
    wr16(O(obj, 4), 8);
    wr16(O(obj, 0x5C), 0);
    wr16(O(obj, 0x5A), (uint16_t)(((int16_t)(0x1E0 - rd16(v_bossCounter)) >> 4) + 1));
}

/* loc_367F0, the retreat (state $24), drift 8, $40 frames */
static void longneck_retreat(uint16_t obj)
{
    wr16(O(obj, 4), 0x24);
    wr16(O(obj, 0x5C), 8);
    wr16(O(obj, 0x5A), 0x40);
}

/* $03671E. State $A, the frame, bubbles, with the neck in state 2, after the wait, on a bob's
 * bottom frame, a move chosen. */
void LongneckIdle(uint16_t obj)
{
    LongneckFrame(obj);
    LongneckBubbles(obj);
    if (rd16(O(obj, 0x174)) != 2) return;
    wr16(O(obj, 0x5A), (uint16_t)(rd16(O(obj, 0x5A)) - 1));
    if ((int16_t)rd16(O(obj, 0x5A)) >= 0) return;
    if (!bit8(O(obj, 0x5E), 0)) return;
    longneck_choose(obj);
}

/* $0366FC. State 8, once the neck's reach is under 6, state $A with neck $E (or 0 while the
 * counter is under $13C), the reach still, then as state $A. */
void LongneckRest(uint16_t obj)
{
    if ((int16_t)(rd16(O(obj, 0x16C)) - 6) < 0) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 0x174), 0xE);
        if ((int16_t)(rd16(v_bossCounter) - 0x13C) < 0) wr16(O(obj, 0x174), 0);
        wr32(O(obj, 0x78), 0);
    }
    LongneckIdle(obj);
}

/* $0367CC. State $26, the frame, the counter up by 4, at $1E0 or over, after the wait, on a
 * bob's bottom frame, a move chosen. */
void LongneckRetreat(uint16_t obj)
{
    LongneckFrame(obj);
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) + 4));
    if ((int16_t)(rd16(v_bossCounter) - 0x1E0) < 0) return;
    wr16(O(obj, 0x5A), (uint16_t)(rd16(O(obj, 0x5A)) - 1));
    if ((int16_t)rd16(O(obj, 0x5A)) >= 0) return;
    if (bit8(O(obj, 0x5E), 0)) longneck_choose(obj);
}

/* $0367B6. State $24, once the neck's reach is under 6, state $26 with neck $A, the reach
 * still, then as state $26. */
void LongneckRetreatStart(uint16_t obj)
{
    if ((int16_t)(rd16(O(obj, 0x16C)) - 6) < 0) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 0x174), 0xA);
        wr32(O(obj, 0x78), 0);
    }
    LongneckRetreat(obj);
}

/* $036804. States $C and $14, the frame, the base's fall slowing by $1E00 a frame to 0, the
 * bob's speed up or over, state on, the fall 0. */
void LongneckStepLeft(uint16_t obj)
{
    LongneckFrame(obj);
    wr32(O(obj, 0x78), rd32(O(obj, 0x78)) + 0x1E00);
    if ((int32_t)rd32(O(obj, 0x78)) >= 0) wr32(O(obj, 0x78), 0);
    if ((int16_t)rd16(O(obj, 0x54)) < 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr32(O(obj, 0x78), 0);
}

/* $036826. States $E and $16, the frame, on a bob's bottom frame, in state $E the counter
 * down $28 (out, the retreat), the rest left of arena x $1BC8 or after the wait, else another
 * step (state $C, the base at -2.375), in state $16, another step until the wait is out, then
 * state $18, no drift. */
void LongneckStepLeftEnd(uint16_t obj)
{
    LongneckFrame(obj);
    if (!bit8(O(obj, 0x5E), 0)) return;
    if (rd16(O(obj, 4)) == 0xE) {
        wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0x28));
        if ((int16_t)rd16(v_bossCounter) < 0) { longneck_retreat(obj); return; }
        if ((int16_t)(rd16(O(obj, 0x58)) - 0x1BC8) < 0) { longneck_rest(obj); return; }
        wr16(O(obj, 0x5A), (uint16_t)(rd16(O(obj, 0x5A)) - 1));
        if ((int16_t)rd16(O(obj, 0x5A)) < 0) { longneck_rest(obj); return; }
    } else {
        wr16(O(obj, 0x5A), (uint16_t)(rd16(O(obj, 0x5A)) - 1));
        if ((int16_t)rd16(O(obj, 0x5A)) < 0) {
            wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
            wr16(O(obj, 0x5C), 0);
            return;
        }
    }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 2));
    wr32(O(obj, 0x78), 0xFFFDA000);
}

/* $036874. State $10, the frame, the base's rise slowing by $2000 a frame to 0, the bob's
 * speed up or over, state $12, the rise 0. */
void LongneckStepRight(uint16_t obj)
{
    LongneckFrame(obj);
    wr32(O(obj, 0x78), rd32(O(obj, 0x78)) - 0x2000);
    if ((int32_t)rd32(O(obj, 0x78)) < 0) wr32(O(obj, 0x78), 0);
    if ((int16_t)rd16(O(obj, 0x54)) < 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr32(O(obj, 0x78), 0);
}

/* $036896. State $12, the frame, on a bob's bottom frame, the counter down $28 (out, the
 * retreat), the rest from arena x $1C98 or after the wait, else another step (state $10, the
 * base at 2.25). */
void LongneckStepRightEnd(uint16_t obj)
{
    LongneckFrame(obj);
    if (!bit8(O(obj, 0x5E), 0)) return;
    wr16(v_bossCounter, (uint16_t)(rd16(v_bossCounter) - 0x28));
    if ((int16_t)rd16(v_bossCounter) < 0) { longneck_retreat(obj); return; }
    if ((int16_t)(rd16(O(obj, 0x58)) - 0x1C98) >= 0) { longneck_rest(obj); return; }
    wr16(O(obj, 0x5A), (uint16_t)(rd16(O(obj, 0x5A)) - 1));
    if ((int16_t)rd16(O(obj, 0x5A)) < 0) { longneck_rest(obj); return; }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 2));
    wr32(O(obj, 0x78), 0x24000);
}

/* $0368CC. State $18, the frame, the neck's reach under 6, state $1A, neck 0, $30 frames. */
void LongneckArrive(uint16_t obj)
{
    LongneckFrame(obj);
    if ((int16_t)(rd16(O(obj, 0x16C)) - 6) >= 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x174), 0);
    wr16(O(obj, 0x5A), 0x30);
}

/* $0368E8. State $1A, the frame, after the frames, the boss message 2 (state $1C). */
void LongneckRoar(uint16_t obj)
{
    LongneckFrame(obj);
    wr16(O(obj, 0x5A), (uint16_t)(rd16(O(obj, 0x5A)) - 1));
    if ((int16_t)rd16(O(obj, 0x5A)) >= 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    MessageStart(2);
}

/* $036900. State $1C, the frame, once the stage timer is set, not on a bob's bottom frame,
 * with the neck in state 2, the camera's least x $A0 less, the flash off, the boss's slot a
 * type $104, and the rest. */
void LongneckStart(uint16_t obj)
{
    LongneckFrame(obj);
    if (rd16(v_stageTimer)) return;
    if (bit8(O(obj, 0x5E), 0)) return;
    if (rd16(O(obj, 0x174)) != 2) return;
    wr16(v_camMinX, (uint16_t)(rd16(v_camMinX) - 0xA0));
    wr8(v_flashFlags, 0);
    wr16(BOSS_SLOT, 0x104);
    longneck_rest(obj);
}

/* $036990. State $20, the death's frame, $C0 frames, the palette tinted up over the last $1C,
 * then gone from the screen (+2 0), $40 frames and $30 more, the H-interrupt effect, the
 * scroll layout and plane B's mode back, every object but types $24 and $134 cleared, a type
 * $354 object (Object354At) and the tint at 28. */
void LongneckDeath(uint16_t obj)
{
    LongneckDeathFrame(obj);
    wr16(O(obj, 0x5A), (uint16_t)(rd16(O(obj, 0x5A)) - 1));
    if ((int16_t)rd16(O(obj, 0x5A)) >= 0) {
        if ((int16_t)(rd16(O(obj, 0x5A)) - 0x1C) >= 0) return;
        TintPalette((uint16_t)(28 - rd16(O(obj, 0x5A))));
        return;
    }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 2), 0);
    wr16(O(obj, 0x5A), 0x40);
    wr16(O(obj, 6), 0);
    wr16(O(obj, 0x4A), 0x30);
    wr16(v_hintEffect, 0);
    wr16(v_hintState, 0);
    wr16(v_scrollLayout, 0);
    wr8(v_scrollModeB, 4);
    ClearObjectsBut(0x24, 0x134);
    Object354At(obj);
    TintPalette(28);
}

/* $0369F6. State $22, the tint down from 16 over the frames, then $30 more, and deleted. */
void LongneckFade(uint16_t obj)
{
    int16_t level = (int16_t)(rd16(O(obj, 0x5A)) - 0x30);
    if (level >= 0) TintPalette((uint16_t)level);
    wr16(O(obj, 0x5A), (uint16_t)(rd16(O(obj, 0x5A)) - 1));
    if ((int16_t)rd16(O(obj, 0x5A)) >= 0) return;
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if ((int16_t)rd16(O(obj, 0x4A)) >= 0) return;
    set8(O(obj, 2), 4);
}

/* ---- the bubbles ---- */

/* loc_372B6, popped, still, a puff */
static void bubble_pop(uint16_t obj)
{
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    PuffBurst(obj);
}

/* $037276. Type $98, deleted left of arena x $1AD8. Popped (a puff, still) once v_spawnDelay
 * is not negative, or dead (+$24 negative) with a shot at the player (DescribedShot0). Else
 * its colour by +$4B's bit 1 (+$4A counting), rising or falling at 2 a frame towards a random
 * height $90 to $21 above the boss's y (less its +$4A's low 7 bits), drifting towards the
 * boss's x for +$48 frames and away after, by a random $1000-$2FFF a frame up to 2 or 4. */
void Bubble(uint16_t obj)
{
    if ((int16_t)((uint16_t)(rd16(v_camX) + rd16(O(obj, 0x10))) - 0x1AD8) < 0) {
        set8(O(obj, 2), 4);
        return;
    }
    if ((int16_t)rd16(v_spawnDelay) >= 0) { bubble_pop(obj); return; }
    if ((int16_t)rd16(O(obj, 0x24)) < 0) {
        uint16_t slot, type;
        if (FreeSlot28(&slot, &type)) {
            wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
            wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
            DescribedShot0(slot, 0x8004, 0);   /* aimed at the player, the angle (d6, stale) unused */
        }
        bubble_pop(obj);
        return;
    }
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) + 1));
    wr16(O(obj, 0xE), 0xE3E8);
    wr16(O(obj, 8), 0xA00);
    wr16(O(obj, 0xA), 0xF4F4);
    if (!bit8(O(obj, 0x4B), 1)) {
        wr16(O(obj, 0xE), 0xE3F1);
        wr16(O(obj, 8), 0x900);
        wr16(O(obj, 0xA), 0xF4FA);
    }
    Random();
    uint32_t d1 = (uint32_t)((rd16(v_random) & 0x1FFF) + 0x1000);
    uint16_t h = (uint16_t)((rd16(v_random) & 0x3F) + (rd16(O(obj, 0x4A)) & 0x7F) + rd16(0xC634) - 0x90);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | h;
    wr32(O(obj, 0x1C), 0x20000);
    if ((int16_t)(h - rd16(O(obj, 0x14))) < 0) wr32(O(obj, 0x1C), 0xFFFE0000);
    int away = 1;
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) {
        wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
        if ((int16_t)(rd16(0xC630) - rd16(O(obj, 0x10))) >= 0) away = 0;
    }
    if (away) {
        if ((int16_t)rd16(O(obj, 0x18)) < 0 && (int16_t)(rd16(O(obj, 0x18)) + 2) < 0) return;
        wr32(O(obj, 0x18), rd32(O(obj, 0x18)) - d1);
        return;
    }
    if ((int16_t)rd16(O(obj, 0x18)) >= 0 && (int16_t)(rd16(O(obj, 0x18)) - 4) >= 0) return;
    wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + d1);
}

/* ---- the shards ---- */

/* loc_374A6, the burst, up at 3 a frame, a quarter of the x speed, a spark in its place */
static void shard_burst(uint16_t obj)
{
    wr16(O(obj, 0x1C), 0xFFFD);
    wr32(O(obj, 0x18), (uint32_t)((int32_t)rd32(O(obj, 0x18)) >> 2));
    wr32(O(obj, 8), 0xE953C);
    Spark88Self(obj);
}

/* $037436. Type $35C, bursting once v_spawnDelay is not negative. Turning (+$48) the way it
 * flies, its flip from SHARD_FLIPS, hit (+$22 bit 7), by the player's shot (bit 4, unseen) no
 * more hits, back at half speed and up at 3, else the burst. Falling by $1000 a frame, on the
 * ground 7 below, the burst. */
void Shard(uint16_t obj)
{
    if ((int16_t)rd16(v_spawnDelay) >= 0) { shard_burst(obj); return; }
    uint16_t d = (int16_t)rd16(O(obj, 0x18)) < 0 ? 1 : 0xFFFF;
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) + d));
    uint16_t k = (uint16_t)(((int16_t)rd16(O(obj, 0x48)) >> 1) & 6);
    wr16(O(obj, 0xE), (uint16_t)((rd16(O(obj, 0xE)) & 0xE7FF) | rom16(SHARD_FLIPS + k)));
    if (bit8(O(obj, 0x22), 7)) {
        clr8(O(obj, 0x22), 7);
        if (!bit8(O(obj, 0x22), 4)) { shard_burst(obj); return; }
        clr8(O(obj, 0x22), 4);
        wr8(O(obj, 0x21), 0);
        wr32(O(obj, 0x18), (uint32_t)(-(int32_t)rd32(O(obj, 0x18)) >> 1));
        wr16(O(obj, 0x1C), 0xFFFD);
    }
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x1000);
    if ((int32_t)rd32(O(obj, 0x1C)) < 0) return;
    uint16_t x = 0, y = 7, word;
    if (!TileNear(obj, &x, &y, &word)) return;
    shard_burst(obj);
}
