/* The tail of the shelled boss's code (type $F4, the routines at $394D8 and on), its head's
 * attribute and place from an angle, a puff of smoke behind it, and its pose script (15 angles
 * tweened in $9400 into the parts' +$56). Alien Soldier's instructions, routine by routine. */
#include "game.h"

#define SINE 0x01B514u              /* words, by the angle from +0, the other axis from -$80 */
#define ANGLES 0x9400u              /* 15 angle tweens, a value in 8.8 and its step */
#define HEAD_ARTS 0x03A0DAu         /* 4 longs, the head's arts by its angle's quarter */
#define POSES 0x03A38Au             /* the poses the scripts' offsets are from */
#define POSE_OFFSETS 0x034C54u      /* 15 bytes, the angles' offsets (sub_348AA's a1) */

/* a word of an object the game keeps as a word address (movea.w sign-extends it) */
static uint16_t objw(uint16_t at, uint16_t off) { return bus_rd16((uint32_t)(int32_t)(int16_t)at + off); }
static uint32_t objl(uint16_t at, uint16_t off) { return bus_rd32((uint32_t)(int32_t)(int16_t)at + off); }

/* $03A010. The head (the part at +$A28) by the angle +$29C plus +$56 plus $20, its attribute
 * +$A2E's bit 12 under a half turn, bit 11 off between $80 and $180, bit 11 flipped with +$54,
 * its art from HEAD_ARTS by the quarter, its place the object +$23E's. With +$A41 the two
 * objects at +$AA1 and +$B01 shown ($C0) and placed one and two steps of the sines back along
 * the angle +$29C plus $80 (mirrored without +$54) from +$23E's, without it, hidden. */
void ShogunHeadPlace(uint16_t obj)
{
    uint16_t d0 = (uint16_t)(rd16(O(obj, 0x29C)) + rd16(O(obj, 0x56)) + 0x20) & 0x1FE;
    clr8(O(obj, 0xA2E), 4);
    if ((int16_t)(d0 - 0x100) < 0) set8(O(obj, 0xA2E), 4);
    set8(O(obj, 0xA2E), 3);
    if ((int16_t)(d0 - 0x180) < 0 && (int16_t)(d0 - 0x80) >= 0) clr8(O(obj, 0xA2E), 3);
    if (rd16(O(obj, 0x54))) wr16(O(obj, 0xA2E), rd16(O(obj, 0xA2E)) ^ 0x800);
    d0 = (uint16_t)(((int16_t)d0 >> 4) & 0xC);
    wr32(O(obj, 0xA28), rom32(HEAD_ARTS + d0));
    uint16_t a0 = rd16(O(obj, 0x23E));
    wr16(O(obj, 0xA30), objw(a0, 0x10));
    wr16(O(obj, 0xA34), objw(a0, 0x14));
    if (!rd8(O(obj, 0xA41))) {
        wr8(O(obj, 0xAA1), 0);
        wr8(O(obj, 0xB01), 0);
        return;
    }
    wr8(O(obj, 0xAA1), 0xC0);
    wr8(O(obj, 0xB01), 0xC0);
    d0 = (uint16_t)(rd16(O(obj, 0x29C)) + 0x80);
    if (!rd16(O(obj, 0x54))) d0 = (uint16_t)-d0;
    d0 &= 0x1FE;
    int32_t d1 = (int16_t)rom16(SINE - 0x80 + d0), d2 = (int16_t)rom16(SINE + d0);
    d1 <<= 7;
    d2 <<= 7;
    uint32_t d3 = objl(a0, 0x10), d4 = objl(a0, 0x14);
    d3 -= (uint32_t)d1;
    d4 -= (uint32_t)d2;
    wr32(O(obj, 0xA90), d3);
    wr32(O(obj, 0xA94), d4);
    d3 -= (uint32_t)d1;
    d4 -= (uint32_t)d2;
    wr32(O(obj, 0xAF0), d3);
    wr32(O(obj, 0xAF4), d4);
    reg_d2 = (uint32_t)d2;
}

/* $03A122. A puff (sub_2A390, sub_2A688) moving against the boss's speed, at a random spot
 * within $20 of it. */
void ShogunSmoke(uint16_t obj)
{
    uint32_t slot, list;
    if (!SpawnDebrisTimed(&slot, &list)) return;
    SpawnEffectA4((uint16_t)slot, list);
    uint16_t a0 = (uint16_t)slot;
    wr8(O(a0, 0x20), 0);
    wr32(O(a0, 0x18), rd32(O(obj, 0x18)));
    wr32(O(a0, 0x1C), rd32(O(obj, 0x1C)));
    wr32(O(a0, 0x18), 0u - rd32(O(a0, 0x18)));
    wr32(O(a0, 0x1C), 0u - rd32(O(a0, 0x1C)));
    uint16_t d0 = (uint16_t)((rd8(v_random) & 0x3F) - 0x20 + rd16(O(obj, 0x10)));
    uint16_t d1 = (uint16_t)((rd8(v_random + 1) & 0x3F) - 0x20 + rd16(O(obj, 0x14)));
    wr16(O(a0, 0x10), d0);
    wr16(O(a0, 0x14), d1);
}

/* $03A2CC. The pose at `pose` reached in `frames` (sub_348AA, 15 angles, the offsets at
 * POSE_OFFSETS), +$C the frames less one. */
void ShogunTween(uint16_t obj, uint32_t pose, uint16_t frames)
{
    wr16(O(obj, 0xC), frames);
    wr16(O(obj, 0xC), (uint16_t)(rd16(O(obj, 0xC)) - 1));
    AnglesTween(pose, POSE_OFFSETS, ANGLES, frames, 14);
}

/* an angle from a byte of ANGLES, twice it, in the circle */
static uint16_t angle_of(uint16_t at) { return (uint16_t)(rd8(at) << 1) & 0x1FE; }

/* $03A172. The pose script at `script` (ROM, entries of a word and a pose's offset from POSES,
 * the word's low byte the frames to the pose, its high byte a signed hold, $FFFF restarts it,
 * $FFFE ends it with +$58 at -2), +$58 the entry, once +$C has run out the next entry starts
 * (+$11E less one, +$17C set), while it runs, the angles step. Then the angles (each twice a
 * byte of ANGLES, some summed) into the parts' +$56, 1, 2, 3-4, 5-6 (+ the 4th), 7, 8-9,
 * 10-11 (+), 12 (+), 13, 14-15, 16-17 (+), 18, 19-20, 21-22 (+), 23 (+). */
void ShogunScript(uint16_t obj, uint32_t script)
{
    /* charged by instruction, paid before each call (the fit was 88 on entry, 698 on leaving)
     * the angles from $3A1E4 688 with the rts */
    wr16(O(obj, 0x17C), 0);
    uint32_t c = 16 + 12;
    if ((int16_t)rd16(O(obj, 0xC)) >= 0) { c += 10; goto step; }
    c += 8;
    for (;;) {
        uint16_t d0 = rd16(O(obj, 0x58));
        c += 12;
        if ((int16_t)d0 < 0) { c += 10; goto angles; }
        uint16_t d3 = rom16(script + d0);
        c += 8 + 14 + 8;
        if (d3 == 0xFFFE) {
            wr16(O(obj, 0x58), d3);
            cpu_charge_insn(c + 8 + 12 + 16);
            return;
        }
        c += 10 + 8;
        if (d3 == 0xFFFF) {
            wr16(O(obj, 0x58), 0);
            c += 8 + 16 + 10;
            continue;
        }
        wr16(O(obj, 0x58), (uint16_t)(rd16(O(obj, 0x58)) + 4));
        wr16(O(obj, 0x11E), (uint16_t)(rd16(O(obj, 0x11E)) - 1));
        wr16(O(obj, 0x17C), (uint16_t)(rd16(O(obj, 0x17C)) + 1));
        wr16(v_scratch, d3);
        d3 &= 0xFF;
        uint32_t pose = POSES + (uint32_t)(int32_t)(int16_t)rom16(script + d0 + 2);
        cpu_charge_insn(c + 10 + 16 + 16 + 16 + 12 + 8 + 14 + 4 + 16 + 4 + 18);
        ShogunTween(obj, pose, d3);
        wr16(O(obj, 0xC), (uint16_t)(rd16(O(obj, 0xC)) + (int8_t)rd8(v_scratch)));
        c = 12 + 4 + 16 + 12;
        if ((int16_t)rd16(O(obj, 0xC)) < 0) { c += 10; goto angles; }
        c += 8;
        break;
    }
step:
    wr16(O(obj, 0xC), (uint16_t)(rd16(O(obj, 0xC)) - 1));
    cpu_charge_insn(c + 16 + 8 + 4 + 20);
    AnglesStep(ANGLES, 14);
    c = 0;
angles:
    cpu_charge_insn(c + 688);
    {
        uint16_t d0, d1;
        d0 = angle_of(ANGLES);
        wr16(O(obj, 0xB6), d0);
        d0 = angle_of(ANGLES + 4);
        wr16(O(obj, 0x116), d0);
        d0 = angle_of(ANGLES + 8);
        wr16(O(obj, 0x176), d0);
        wr16(O(obj, 0x1D6), d0);
        d1 = (uint16_t)((rd8(ANGLES + 0xC) << 1) + d0) & 0x1FE;
        wr16(O(obj, 0x236), d1);
        wr16(O(obj, 0x296), d1);
        d0 = angle_of(ANGLES + 0x10);
        wr16(O(obj, 0x2F6), d0);
        d0 = angle_of(ANGLES + 0x14);
        wr16(O(obj, 0x356), d0);
        wr16(O(obj, 0x3B6), d0);
        d1 = (uint16_t)((rd8(ANGLES + 0x18) << 1) + d0) & 0x1FE;
        wr16(O(obj, 0x416), d1);
        wr16(O(obj, 0x476), d1);
        d0 = (uint16_t)((rd8(ANGLES + 0x1C) << 1) + d1) & 0x1FE;
        wr16(O(obj, 0x4D6), d0);
        d0 = angle_of(ANGLES + 0x20);
        wr16(O(obj, 0x536), d0);
        d0 = angle_of(ANGLES + 0x24);
        wr16(O(obj, 0x596), d0);
        wr16(O(obj, 0x5F6), d0);
        d1 = (uint16_t)((rd8(ANGLES + 0x28) << 1) + d0) & 0x1FE;
        wr16(O(obj, 0x656), d1);
        wr16(O(obj, 0x6B6), d1);
        d0 = angle_of(ANGLES + 0x2C);
        wr16(O(obj, 0x716), d0);
        d0 = angle_of(ANGLES + 0x30);
        wr16(O(obj, 0x776), d0);
        wr16(O(obj, 0x7D6), d0);
        d1 = (uint16_t)((rd8(ANGLES + 0x34) << 1) + d0) & 0x1FE;
        wr16(O(obj, 0x836), d1);
        wr16(O(obj, 0x896), d1);
        d0 = (uint16_t)((rd8(ANGLES + 0x38) << 1) + d1) & 0x1FE;
        wr16(O(obj, 0x8F6), d0);
    }
}
