/* The player's shots and the pieces they throw, the routines of their object types (the slots at
 * $BFC0-$C620 RunShots runs). An object's fields, +0 its type, +2 flags (bit 15 shown, bit 12
 * gone at the animation's end, bit 4 to be freed), +8 its mapping or script, +$C the animation's
 * frame, +$E the sprite's attribute word, +$10 x and +$14 y (16.16), +$18 and +$1C their speeds,
 * +$20 its sprite bucket, +$22 / +$23 the hits it took (bit 7, bits 6 and 4). */
#include "game.h"

#define SINE_TABLE   0x01B514u   /* words, $200 bytes a turn, x's from +0, y's from -$80 */
#define SPARK_SPEEDS 0x019632u   /* longs, 8 x speeds, then (at +$20) 8 y speeds */
#define BURST_SPEEDS 0x019772u   /* the same for the burst's pieces */

/* asr.l by a register, the count modulo 64, everything shifted out past 31 */
static uint32_t asr32(uint32_t v, uint16_t n)
{
    n &= 63;
    if (n > 31) return (int32_t)v < 0 ? 0xFFFFFFFFu : 0;
    return (uint32_t)((int32_t)v >> n);
}

/* bclr #n on a byte, whether the bit was set */
static int take_bit(uint16_t a, int n)
{
    int was = bit8(a, n);
    clr8(a, n);
    return was;
}

static void free_me(uint16_t obj) { set8((uint16_t)(obj + 2), 4); }

/* move.w #v,$2 when the animation's frame (+$C) is $80 or more (cmpi.w #$80 / bmi) */
static int anim_done(uint16_t obj) { return (int16_t)(rd16((uint16_t)(obj + 0xC)) - 0x80) >= 0; }

static void add32(uint16_t a, uint32_t v) { wr32(a, rd32(a) + v); }

/* $017884. A trail of the dash (type $250), gone when the player's action bit 4 is off or +$48
 * runs out, else its x speed (+$18) grows by +$4C, shown on every other frame (bit 0 of +$49). */
void DashTrail(uint16_t obj)
{
    if (!bit8(v_playerAction, 4)) { free_me(obj); return; }
    wr16((uint16_t)(obj + 0x48), (uint16_t)(rd16((uint16_t)(obj + 0x48)) - 1));
    if ((int16_t)rd16((uint16_t)(obj + 0x48)) < 0) { free_me(obj); return; }
    wr32((uint16_t)(obj + 0x18), rd32((uint16_t)(obj + 0x18)) + rd32((uint16_t)(obj + 0x4C)));
    set8((uint16_t)(obj + 2), 7);
    if (bit8((uint16_t)(obj + 0x49), 0)) clr8((uint16_t)(obj + 2), 7);
}

/* $0178BC. Type $304, the sprite's flip bits from v_shotFlip, flags $1000 at the animation's
 * end. */
void ShotFlipAnim(uint16_t obj)
{
    wr16((uint16_t)(obj + 0xE), rd16((uint16_t)(obj + 0xE)) & 0xE7FF);
    wr16((uint16_t)(obj + 0xE), rd16((uint16_t)(obj + 0xE)) | rd16(v_shotFlip));
    if (anim_done(obj)) wr16((uint16_t)(obj + 2), 0x1000);
}

/* $0188EE. Type $334, gone when hit (bit 7 of +$22) or at the animation's end. */
void ShotUntilHit(uint16_t obj)
{
    if (take_bit((uint16_t)(obj + 0x22), 7) || anim_done(obj)) free_me(obj);
}

/* $018906. Type $3C, a shot circling the player, v_orbitRadius from the player's centre (moved
 * by v_orbitDX, v_orbitDY) at the angle v_orbitAngle + its own (+$50). The one whose +$48 is
 * v_orbitLead places the sprite at $C2C0 on itself on odd frames, and hides it on even ones. */
void ShotOrbit(uint16_t obj)
{
    wr16((uint16_t)(obj + 0x56), 0);
    int16_t cx = (int16_t)(rd16(PLAYER_OBJ + 0x10) + rd16(v_orbitDX));
    int16_t cy = (int16_t)(rd16(PLAYER_OBJ + 0x14) + rd16(v_orbitDY));
    int16_t r = (int16_t)rd16(v_orbitRadius);
    uint16_t a = (uint16_t)((rd16(v_orbitAngle) + rd16((uint16_t)(obj + 0x50))) & 0x1FE);
    int32_t dy = (int16_t)rom16(SINE_TABLE - 0x80 + a) * r;
    int32_t dx = (int16_t)rom16(SINE_TABLE + a) * r;
    wr16((uint16_t)(obj + 0x14), (uint16_t)(((uint32_t)dy << 2 >> 16) + (uint16_t)cy));
    wr16((uint16_t)(obj + 0x10), (uint16_t)(((uint32_t)dx << 2 >> 16) + (uint16_t)cx));
    reg_d2 = ((uint32_t)dx << 18) | (uint16_t)(((uint32_t)dx << 2 >> 16) + (uint16_t)cx);   /* swapped, x */
    if (rd16(v_orbitLead) != rd16((uint16_t)(obj + 0x48))) return;
    uint16_t mark = 0xC2C0;
    if (!(rd8(v_gameFrames + 1) & 1)) {
        clr8((uint16_t)(mark + 2), 7);
        return;
    }
    set8((uint16_t)(mark + 2), 7);
    wr16((uint16_t)(mark + 0x10), rd16((uint16_t)(obj + 0x10)));
    wr16((uint16_t)(mark + 0x14), rd16((uint16_t)(obj + 0x14)));
}

/* the spark a hit throws (loc_18A2C), type $18C, its speed one of SPARK_SPEEDS by the random
 * number, halved, sound $C8 */
static void become_spark(uint16_t obj)
{
    wr16(obj, 0x18C);
    wr16((uint16_t)(obj + 2), 0x8C80);
    wr8((uint16_t)(obj + 0x21), 0);
    uint16_t i = rd16(v_random) & 0x7C;
    wr32((uint16_t)(obj + 0x1C), (uint32_t)((int32_t)rom32(SPARK_SPEEDS + i) >> 1));
    wr32((uint16_t)(obj + 0x18), (uint32_t)((int32_t)rom32(SPARK_SPEEDS + 0x20 + i) >> 1));
    QueueSoundUnless2(0xC8);
}

/* $01898E. Type $14, hit (bit 7 of +$22, or bit 6 of +$23 without bit 4) it flies off at a
 * random angle as an explosion ($2AE8A), bits 6 and 4 of +$23 make it a spark, else its timer
 * (+$5E) runs, then it slows to half as another ($2AD16). */
void ShotKnock(uint16_t obj)
{
    /* charged by instruction (the 68000's times, SpawnEffectA4Self and the sound charge their
     * own), the median was 102 */
    uint32_t c = 20 + 10;    /* bclr, bne.s taken */
    if (!take_bit((uint16_t)(obj + 0x22), 7)) {
        c = 20 + 8 + 20;
        if (!take_bit((uint16_t)(obj + 0x23), 6)) {
            c += 10 + 16;    /* beq.s taken, subq.w */
            wr16((uint16_t)(obj + 0x5E), (uint16_t)(rd16((uint16_t)(obj + 0x5E)) - 1));
            if ((int16_t)rd16((uint16_t)(obj + 0x5E)) >= 0) { cpu_charge_insn(c + 10 + 16); return; }
            /* clr.b, the two halvings (move.l, asr.l #1, move.l), lea, jmp */
            cpu_charge_insn(c + 8 + 16 + 2 * (16 + 10 + 16) + 12 + 12);
            wr8((uint16_t)(obj + 0x21), 0);
            wr32((uint16_t)(obj + 0x18), (uint32_t)((int32_t)rd32((uint16_t)(obj + 0x18)) >> 1));
            wr32((uint16_t)(obj + 0x1C), (uint32_t)((int32_t)rd32((uint16_t)(obj + 0x1C)) >> 1));
            SpawnEffectA4Self(obj, 0x02AD16);
            return;
        }
        c += 8 + 20;
        if (take_bit((uint16_t)(obj + 0x23), 4)) {
            /* bne.s taken, the look 24 + 8 + 12 + 12 + 16 + 16, the spark 12 + 16 + 16 + 8 + 4 +
             * 12 + 8 + 18 + 18 + 10 + 10 + 16 + 16 + 8, the jmp */
            cpu_charge_insn(c + 10 + 88 + 172 + 12);
            wr32((uint16_t)(obj + 0x4A), 0x01805C);
            wr16((uint16_t)(obj + 0xE), (uint16_t)(0x456C + rd16(v_shotPriority)));
            wr16((uint16_t)(obj + 8), 0xF00);
            wr16((uint16_t)(obj + 0xA), 0xF0F0);
            become_spark(obj);
            return;
        }
        c += 8;
    }
    /* movea.l, move.w, andi.w, the two reads, ext.l, asl.l #4, the two move.l, lea, jsr */
    cpu_charge_insn(c + 12 + 12 + 8 + 14 + 14 + 4 + 4 + 16 + 16 + 16 + 16 + 12 + 20);
    uint16_t a = rd16(v_random) & 0x1FE;
    int32_t vy = (int16_t)rom16(SINE_TABLE - 0x80 + a), vx = (int16_t)rom16(SINE_TABLE + a);
    wr32((uint16_t)(obj + 0x1C), (uint32_t)vy << 4);
    wr32((uint16_t)(obj + 0x18), (uint32_t)vx << 4);
    reg_d2 = (uint32_t)vx << 4;
    SpawnEffectA4Self(obj, 0x02AE8A);
    cpu_charge_insn(16 + 16);
    wr16((uint16_t)(obj + 2), 0x8C80);
}

/* gone off the screen's box, x $80-$1BF, y $A0-$15F (cmpi / bmi, bpl) */
static int off_box(uint16_t obj)
{
    uint16_t x = rd16((uint16_t)(obj + 0x10)), y = rd16((uint16_t)(obj + 0x14));
    return (int16_t)(x - 0x80) < 0 || (int16_t)(x - 0x1C0) >= 0
        || (int16_t)(y - 0xA0) < 0 || (int16_t)(y - 0x160) >= 0;
}

/* $018A66. Type $18C, the spark, its 8 frames from the table at +$4A (attribute, mapping word
 * at +$10, +$A's at +$20), gone off the box, falling unless v_playerMode's bit 0. */
void Spark(uint16_t obj)
{
    uint16_t f = (uint16_t)((rd16((uint16_t)(obj + 0x48)) + 2) & 0xE);
    wr16((uint16_t)(obj + 0x48), f);
    uint32_t t = rd32((uint16_t)(obj + 0x4A));
    wr16((uint16_t)(obj + 0xE), bus_rd16(t + f) | rd16(v_shotPriority));
    wr16((uint16_t)(obj + 8), bus_rd16(t + 0x10 + f));
    wr16((uint16_t)(obj + 0xA), bus_rd16(t + 0x20 + f));
    /* charged by instruction (the 68000's times), 134, 28 a test of the box, 46 off it, 16 and
     * 26 or 56 in it */
    {
        uint16_t x = rd16((uint16_t)(obj + 0x10)), y = rd16((uint16_t)(obj + 0x14));
        uint32_t c = 134 + 16;
        if ((int16_t)(x - 0x80) < 0) c += 10;
        else if (c += 12 + 16, (int16_t)(x - 0x1C0) >= 0) c += 10;
        else if (c += 12 + 16, (int16_t)(y - 0xA0) < 0) c += 10;
        else if (c += 12 + 16, (int16_t)(y - 0x160) >= 0) c += 10;
        else c += 12 + 16 + (rd8(v_playerMode) & 1 ? 10 : 8 + 32) - 20;
        cpu_charge_insn(c + 20 + 16);
    }
    if (off_box(obj)) { free_me(obj); return; }
    if (!(rd8(v_playerMode) & 1)) add32((uint16_t)(obj + 0x1C), 0x4000);
}

/* the hit's spark from a type that has its own look (loc_18AF6, loc_18BA8) */
static void small_spark(uint16_t obj)
{
    wr16((uint16_t)(obj + 0xE), (uint16_t)(0x44D6 + rd16(v_shotPriority)));
    wr16((uint16_t)(obj + 8), 0xA00);
    wr16((uint16_t)(obj + 0xA), 0xF4F4);
    wr32((uint16_t)(obj + 0x4A), 0x01818E);
    become_spark(obj);
}

/* stopped, an explosion ($2ACA6) */
static void stop_explode(uint16_t obj)
{
    wr32((uint16_t)(obj + 0x18), 0);
    wr32((uint16_t)(obj + 0x1C), 0);
    SpawnEffectA4Self(obj, 0x02ACA6);
}

/* $018ACA. Type $124, hit, an explosion, bits 6 and 4 of +$23, a spark, else gone when +$48
 * runs out. */
void ShotTimed(uint16_t obj)
{
    if (!take_bit((uint16_t)(obj + 0x22), 7)) {
        if (!take_bit((uint16_t)(obj + 0x23), 6)) {
            wr16((uint16_t)(obj + 0x48), (uint16_t)(rd16((uint16_t)(obj + 0x48)) - 1));
            if ((int16_t)rd16((uint16_t)(obj + 0x48)) < 0) free_me(obj);
            return;
        }
        if (take_bit((uint16_t)(obj + 0x23), 4)) { small_spark(obj); return; }
    }
    stop_explode(obj);
}

/* $018B2A. Type $22C, hit, it becomes a slow ring (type $400, an eighth of its speed) when
 * v_homingTable's high word is set, an explosion otherwise, bits 6 and 4 of +$23, a spark, else
 * it shrinks through four looks as +$5E runs down by 2. */
void ShotShrink(uint16_t obj)
{
    if (!take_bit((uint16_t)(obj + 0x22), 7)) {
        if (!take_bit((uint16_t)(obj + 0x23), 6)) {
            wr16((uint16_t)(obj + 0x5E), (uint16_t)(rd16((uint16_t)(obj + 0x5E)) - 2));
            if ((int16_t)rd16((uint16_t)(obj + 0x5E)) < 0) { free_me(obj); return; }
            uint16_t i = (uint16_t)((int16_t)rd16((uint16_t)(obj + 0x5E)) >> 2);
            if ((int16_t)(i - 6) >= 0) i = 6;
            i &= 6;
            wr16((uint16_t)(obj + 0xE), rom16(0x018C06u + i) | rd16(v_shotPriority));
            wr16((uint16_t)(obj + 8), rom16(0x018C0Eu + i));
            wr16((uint16_t)(obj + 0xA), rom16(0x018C16u + i));
            return;
        }
        if (take_bit((uint16_t)(obj + 0x23), 4)) { small_spark(obj); return; }
    }
    if (!rd16(v_homingTable)) { stop_explode(obj); return; }
    wr32((uint16_t)(obj + 0x18), (uint32_t)((int32_t)rd32((uint16_t)(obj + 0x18)) >> 3));
    wr32((uint16_t)(obj + 0x1C), (uint32_t)((int32_t)rd32((uint16_t)(obj + 0x1C)) >> 3));
    wr16(obj, 0x400);
    wr16((uint16_t)(obj + 2), 0xEC00);
    wr16((uint16_t)(obj + 0xE), 0x480 | rd16(v_shotPriority));
    wr32((uint16_t)(obj + 8), 0x0E9560);
    wr16((uint16_t)(obj + 0xC), 0);
    wr16((uint16_t)(obj + 0x26), 5);
    if (!rd16(v_difficulty)) wr16((uint16_t)(obj + 0x26), 6);
}

/* $018C26. Type $400, the ring, the screen tinted (level $A0, red and green, 4 a frame), its
 * collision (+$21) off once +$26 is negative, flags $1000 at the animation's end. */
void ShotRing(uint16_t obj)
{
    wr16(v_tintLevel, 0xA0);
    wr8(v_tintFlags, 0x60);
    wr8(v_tintSpeed, 4);
    if ((int16_t)rd16((uint16_t)(obj + 0x26)) < 0) wr8((uint16_t)(obj + 0x21), 0);
    if (anim_done(obj)) wr16((uint16_t)(obj + 2), 0x1000);
}

/* $018C52. Type $18, hit (bit 6 of +$23, or bit 7 of +$22), it throws a piece into $C320's
 * slots (one slot in two, not from an odd one) flying off by its angle (+$56) plus the drift,
 * and is gone, else it drifts (v_driftY, v_driftX) through its 8 looks as +$48 runs down by 2. */
void ShotBurst(uint16_t obj)
{
    if (take_bit((uint16_t)(obj + 0x23), 6) || take_bit((uint16_t)(obj + 0x22), 7)) {
        uint16_t piece;
        if (!(obj & 0x20) && FindPieceSlot(&piece)) {
            SpawnEffectA4(piece, (rd8(v_random) & 0x80) ? 0x02AF5A : 0x02AF8C);
            wr16((uint16_t)(piece + 2), 0x8C80);
            wr16((uint16_t)(piece + 0x10), rd16((uint16_t)(obj + 0x10)));
            wr16((uint16_t)(piece + 0x14), rd16((uint16_t)(obj + 0x14)));
            wr8((uint16_t)(piece + 0x20), rd8((uint16_t)(obj + 0x20)));
            wr8((uint16_t)(piece + 0x20), (uint8_t)(rd8((uint16_t)(piece + 0x20)) - 4));
            if ((int8_t)rd8((uint16_t)(piece + 0x20)) < 0) wr8((uint16_t)(piece + 0x20), 0);
            uint16_t i = (uint16_t)((rd16((uint16_t)(obj + 0x56)) + 0x20) & 0x7C);
            uint32_t vy = rom32(BURST_SPEEDS + i), vx = rom32(BURST_SPEEDS + 0x20 + i);
            if (!(rd8(v_gameFrames + 1) & 2)) { vy = 0 - vy; vx = 0 - vx; }
            vy = (uint32_t)((int32_t)vy >> 2) + rd32(v_driftY);
            vx = (uint32_t)((int32_t)vx >> 2) + rd32(v_driftX);
            wr32((uint16_t)(piece + 0x18), vx);
            wr32((uint16_t)(piece + 0x1C), vy);
        }
        free_me(obj);
        return;
    }
    add32((uint16_t)(obj + 0x18), rd32(v_driftX));
    add32((uint16_t)(obj + 0x1C), rd32(v_driftY));
    wr16((uint16_t)(obj + 0x48), (uint16_t)(rd16((uint16_t)(obj + 0x48)) - 2));
    if ((int16_t)rd16((uint16_t)(obj + 0x48)) < 0) { free_me(obj); return; }
    uint16_t f = rd16((uint16_t)(obj + 0x48));
    wr16((uint16_t)(obj + 0xE), rom16(0x018D2Eu + f) | rd16(v_shotPriority) | rd16(v_shotFlip));
    wr16((uint16_t)(obj + 8), rom16(0x018D3Eu + f));
    wr16((uint16_t)(obj + 0xA), rom16(0x018D4Eu + f));
}

/* $018D5E. Types $6C and $200, the homing shot, hit, it stops and becomes the small flash, its
 * timer (+$48) out, it turns (on the frames its slot's parity says) toward v_homingTarget, or a
 * random angle without one, by 6-12 a turn up to $F frames more, then is gone. Its speed is
 * v_homingTable's for its angle (+$56), shifted right by v_homingShift. */
void ShotHoming(uint16_t obj)
{
    /* charged by instruction (the 68000's times, asr.l by a count 8 + 2 a step, Atan2's jsr 20,
     * the jmp to Spark188 12, the callees' time theirs), the median was 474 */
    uint32_t c = 20;
    int restart;
    if (take_bit((uint16_t)(obj + 0x22), 7)) { restart = 1; c += 10; }
    else {
        restart = take_bit((uint16_t)(obj + 0x23), 4);
        c += 8 + 20 + (restart ? 8 : 10);
    }
    if (restart) {
        cpu_charge_insn(c + 16 + 24 + 24 + 24 + 12);
        wr16((uint16_t)(obj + 0x48), 3);
        wr32((uint16_t)(obj + 8), 0x0E9680);
        wr32((uint16_t)(obj + 0x18), 0);
        wr32((uint16_t)(obj + 0x1C), 0);
        Spark188(obj);
        return;
    }
    c += 16;
    wr16((uint16_t)(obj + 0x48), (uint16_t)(rd16((uint16_t)(obj + 0x48)) - 1));
    if ((int16_t)rd16((uint16_t)(obj + 0x48)) < 0) {
        c += 12 + 16;
        if ((int16_t)(rd16((uint16_t)(obj + 0x48)) - 0xFFF1) < 0) { cpu_charge_insn(c + 8 + 20 + 16); free_me(obj); return; }
        c += 10 + 4 + 16;
        int odd = rd8(v_gameFrames + 1) & 1;
        c += odd ? 10 + 10 + ((obj & 0x20) ? 8 : 10) : 12 + 10 + ((obj & 0x20) ? 8 + 10 : 10);
        if (odd == !!(obj & 0x20)) {
            uint16_t target = rd16(v_homingTarget), want;
            c += 12;
            if (!target) {
                c += 8 + 12 + 10;
                want = rd16(v_random);
            } else {
                c += 10 + 12 + 4 + 12 + 12 + 12 + 12 + 20 + 8 + 12 + 12;   /* (bclr #0,d0, 12) */
                uint16_t t = target & (uint16_t)~1;
                uint32_t dy = (uint16_t)(rd16((uint16_t)(t + 0x14)) - rd16((uint16_t)(obj + 0x14))), a0;
                uint16_t angle = Atan2((uint16_t)(rd16((uint16_t)(t + 0x10)) - rd16((uint16_t)(obj + 0x10))), &dy, &a0);
                wr16(v_scratch, (uint16_t)((int16_t)angle >> 1));
                want = (uint16_t)(((uint16_t)((int16_t)angle >> 1) & 0xFF00) | rd8(v_scratch));
            }
            want &= 0x7C;
            c += 8 + 12 + 8 + 4 + 12;
            uint16_t step = (uint16_t)((rd16(v_random) & 6) + 6);
            uint16_t d = (uint16_t)(want - rd16((uint16_t)(obj + 0x56)));
            int left;
            if ((int16_t)d < 0) { left = (int16_t)(d - 0xFFC0) < 0; c += 10 + 8 + (left ? 10 : 8); }
            else { left = (int16_t)(d - 0x40) < 0; c += 8 + 8 + (left ? 8 : 10); }
            if (left) { c += 16 + 10; wr16((uint16_t)(obj + 0x56), (uint16_t)(rd16((uint16_t)(obj + 0x56)) + step)); }
            else { c += 16; wr16((uint16_t)(obj + 0x56), (uint16_t)(rd16((uint16_t)(obj + 0x56)) - step)); }
        }
    } else c += 10;
    uint16_t angle = rd16((uint16_t)(obj + 0x56)) & 0x7E;
    wr16((uint16_t)(obj + 0x56), angle);
    angle &= 0x7C;
    uint32_t t = rd32(v_homingTable);
    uint16_t shift = rd16(v_homingShift);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | shift;
    c += 12 + 8 + 12 + 8 + 16 + 18 + 18 + 12 + 2 * (8 + 2 * (shift & 63)) + 16 + 16 + 12;
    wr32((uint16_t)(obj + 0x1C), asr32(bus_rd32(t + angle), shift));
    wr32((uint16_t)(obj + 0x18), asr32(bus_rd32(t + 0x20 + angle), shift));
    uint16_t f = rd16((uint16_t)(obj + 0x48));
    if ((int16_t)f >= 0) { f = 4; c += 8 + 4; } else c += 10;
    f &= 0xE;
    c += 8 + 14 + 12 + 12 + 12 + 8;
    wr16((uint16_t)(obj + 0xE), rom16(0x018E82u + f) | rd16(v_shotPriority) | rd16(v_shotFlip));
    if ((int16_t)(f - 4) < 0) {
        c += 10 + 16 + 16 + 16;
        wr16((uint16_t)(obj + 8), 0x500);
        wr16((uint16_t)(obj + 0xA), 0xF8F8);
    } else {
        c += 8 + 16 + 16 + 16;
        wr16((uint16_t)(obj + 8), 0xA00);
        wr16((uint16_t)(obj + 0xA), 0xF4F4);
    }
    cpu_charge_insn(c);
}

/* $018E92. Types $70 and $A0, the shadow of the shot $300 slots below (on odd frames $360), one
 * frame behind it (its place less its speed), while that slot's type is +$48, else put at x
 * $40. */
void ShotShadow(uint16_t obj)
{
    uint16_t src = (uint16_t)(obj - ((rd8(v_gameFrames + 1) & 1) ? 0x360 : 0x300));
    if (rd16((uint16_t)(obj + 0x48)) != rd16(src)) {
        wr16((uint16_t)(obj + 0x10), 0x40);
        return;
    }
    cpu_charge(130);                                      /* the copy (the oracle, 784 master clocks, 913 more when the shot is there) */
    wr16((uint16_t)(obj + 0x10), (uint16_t)(rd16((uint16_t)(src + 0x10)) - rd16((uint16_t)(src + 0x18))));
    wr16((uint16_t)(obj + 0x14), (uint16_t)(rd16((uint16_t)(src + 0x14)) - rd16((uint16_t)(src + 0x1C))));
    wr16((uint16_t)(obj + 0xE), rd16((uint16_t)(src + 0xE)));
    wr16((uint16_t)(obj + 8), rd16((uint16_t)(src + 8)));
    wr16((uint16_t)(obj + 0xA), rd16((uint16_t)(src + 0xA)));
    wr8((uint16_t)(obj + 0x20), rd8((uint16_t)(src + 0x20)));
}

/* $018EE8. Type $60, while +$5E runs down it moves back by +$48 (y) and +$4C (x), its collision
 * $40 on the last frame, then as type $64. */
void ShotBack(uint16_t obj)
{
    wr16((uint16_t)(obj + 0x5E), (uint16_t)(rd16((uint16_t)(obj + 0x5E)) - 1));
    if ((int16_t)rd16((uint16_t)(obj + 0x5E)) >= 0) {
        if (!rd16((uint16_t)(obj + 0x5E))) wr8((uint16_t)(obj + 0x21), 0x40);
        uint32_t dy = rd32((uint16_t)(obj + 0x48)), dx = rd32((uint16_t)(obj + 0x4C));
        wr32((uint16_t)(obj + 0x14), rd32((uint16_t)(obj + 0x14)) - dy);
        wr32((uint16_t)(obj + 0x10), rd32((uint16_t)(obj + 0x10)) - dx);
    }
    ShotScatter(obj);
}

/* $018F06. Type $64, when hit (bit 6 of +$23, bit 4 too, sound $C8) it scatters two pieces,
 * itself and the slot $300 above it at its place, with no hit, its vitality (+$26) gone, it
 * stops as an explosion ($2AECC). */
void ShotScatter(uint16_t obj)
{
    if (!bit8((uint16_t)(obj + 0x23), 6)) {
        if ((int16_t)rd16((uint16_t)(obj + 0x26)) < 0) {
            SpawnEffectSelf(obj, 0x02AECC);
            wr16((uint16_t)(obj + 2), 0x8080);
            wr32((uint16_t)(obj + 0x18), 0);
            wr32((uint16_t)(obj + 0x1C), 0);
        }
        return;
    }
    if (bit8((uint16_t)(obj + 0x23), 4)) QueueSoundUnless2(0xC8);
    ScatterPiece(obj);
    uint16_t other = (uint16_t)(obj + 0x300);
    wr16((uint16_t)(other + 0x10), rd16((uint16_t)(obj + 0x10)));
    wr16((uint16_t)(other + 0x14), rd16((uint16_t)(obj + 0x14)));
    ScatterPiece(other);
}

/* a piece's speed, a random angle's, shifted left by 3 or 4 (2 or 3, shift) at random in x and y */
static void scatter(uint16_t piece, int shift)
{
    /* charged by instruction (lea abs.l 12, jsr abs.l 20, move.w #,d16 16, move.b abs.w 12,
     * andi.w # 8, addq.w 4, movea.l # 12, move.w abs.w 12, move.w (d8,a1,Xn) 14, ext.l 4,
     * asl.l 8 + 2 a bit, move.l to d16 16, rts 16), paid before the call */
    cpu_charge_insn(12 + 20);
    SpawnEffect(piece, 0x02AF48);
    wr16((uint16_t)(piece + 2), 0x8C80);
    int sy = (rd8(v_random) & 1) + shift, sx = (rd8(v_random + 1) & 1) + shift;
    cpu_charge_insn(16 + 12 + 12 + 8 + 8 + 4 + 4 + 12 + 12 + 8 + 14 + 14 + 4 + 4 + (8 + 2 * (uint32_t)sy) + (8 + 2 * (uint32_t)sx) + 16 + 16 + 16);
    uint16_t a = rd16(v_random) & 0x1FE;
    int32_t vy = (int16_t)rom16(SINE_TABLE - 0x80 + a), vx = (int16_t)rom16(SINE_TABLE + a);
    wr32((uint16_t)(piece + 0x1C), (uint32_t)vy << sy);
    wr32((uint16_t)(piece + 0x18), (uint32_t)vx << sx);
    reg_d2 = (uint32_t)vx << sx;
}

/* $018F58. The slot a0 a piece ($2AF48) flying off at a random angle. */
void ScatterPiece(uint16_t piece) { scatter(piece, 3); }

/* $019084. The same, slower. */
void ScatterPieceSlow(uint16_t piece) { scatter(piece, 2); }

/* $018FA6. Types $74 and $270, a shot carried with the player (its offset +$58, +$5A from the
 * player's place plus what its speeds added up at +$50, +$54) until +$5E runs out, then it
 * leaves a piece (in the slot $300 above, a quarter of its speed) and is gone, hit, it scatters
 * as ShotScatter's but slower, its vitality gone, an explosion ($2AF1E). */
void ShotCarried(uint16_t obj)
{
    if (bit8((uint16_t)(obj + 0x23), 6)) {
        if (bit8((uint16_t)(obj + 0x23), 4)) QueueSoundUnless2(0xC8);
        ScatterPieceSlow(obj);
        uint16_t other = (uint16_t)(obj + 0x300);
        wr16((uint16_t)(other + 0x10), rd16((uint16_t)(obj + 0x10)));
        wr16((uint16_t)(other + 0x14), rd16((uint16_t)(obj + 0x14)));
        ScatterPieceSlow(other);
        return;
    }
    if ((int16_t)rd16((uint16_t)(obj + 0x26)) < 0) {
        SpawnEffectSelf(obj, 0x02AF1E);
        wr16((uint16_t)(obj + 2), 0x8080);
        wr32((uint16_t)(obj + 0x18), 0);
        wr32((uint16_t)(obj + 0x1C), 0);
        return;
    }
    wr16((uint16_t)(obj + 0x5E), (uint16_t)(rd16((uint16_t)(obj + 0x5E)) - 1));
    if ((int16_t)rd16((uint16_t)(obj + 0x5E)) < 0) {
        free_me(obj);
        wr8((uint16_t)(obj + 0x21), 0);
        uint16_t other = (uint16_t)(obj + 0x300);
        wr16((uint16_t)(other + 0x10), rd16((uint16_t)(obj + 0x10)));
        wr16((uint16_t)(other + 0x14), rd16((uint16_t)(obj + 0x14)));
        wr32((uint16_t)(other + 0x18), (uint32_t)((int32_t)rd32((uint16_t)(obj + 0x18)) >> 2));
        wr32((uint16_t)(other + 0x1C), (uint32_t)((int32_t)rd32((uint16_t)(obj + 0x1C)) >> 2));
        SpawnEffect(other, 0x02AF48);
        wr16((uint16_t)(other + 2), 0x8C80);
        return;
    }
    wr16((uint16_t)(obj + 2), 0x8080);
    uint32_t sx = rd32((uint16_t)(obj + 0x50)) + rd32((uint16_t)(obj + 0x18));
    wr32((uint16_t)(obj + 0x50), sx);
    wr16((uint16_t)(obj + 0x10), (uint16_t)(rd16((uint16_t)(obj + 0x58)) + rd16(PLAYER_OBJ + 0x10) + (sx >> 16)));
    uint32_t sy = rd32((uint16_t)(obj + 0x54)) + rd32((uint16_t)(obj + 0x1C));
    wr32((uint16_t)(obj + 0x54), sy);
    wr16((uint16_t)(obj + 0x14), (uint16_t)(rd16((uint16_t)(obj + 0x5A)) + rd16(PLAYER_OBJ + 0x14) + (sy >> 16)));
}

/* $0190D2. A spark from the object (a5) into the first free shot slot of 16 (none free
 * nothing), type $7C, at a random angle's speed slowing by itself (+$4E, +$50) each frame. */
void ThrowSpark(uint16_t obj)
{
    uint16_t s = 0xBFC0;
    for (int n = 0;; n++) {
        if (!rd16(s)) break;
        s = (uint16_t)(s + 0x60);
        if (n == 15) return;
    }
    wr16(s, 0x7C);
    wr16((uint16_t)(s + 2), 0xEC00);
    wr8((uint16_t)(s + 0x21), 0);
    wr16((uint16_t)(s + 0x10), rd16((uint16_t)(obj + 0x10)));
    wr16((uint16_t)(s + 0x14), rd16((uint16_t)(obj + 0x14)));
    wr16((uint16_t)(s + 0xE), 0x480);
    wr16((uint16_t)(s + 0xE), rd16((uint16_t)(s + 0xE)) | rd16(v_shotPriority));
    wr32((uint16_t)(s + 8), 0x0E9560);
    wr16((uint16_t)(s + 0xC), 0);
    uint16_t vy = rom16(SINE_TABLE - 0x80 + (rd16(v_random) & 0x1FE));
    uint16_t vx = rom16(SINE_TABLE + ((uint16_t)(rd16(v_gameFrames) << 5) & 0x1FE));
    wr16((uint16_t)(s + 0x4E), vy);
    wr16((uint16_t)(s + 0x50), vx);
    wr32((uint16_t)(s + 0x1C), (uint32_t)(int32_t)(int16_t)vy << 5);
    wr32((uint16_t)(s + 0x18), (uint32_t)(int32_t)(int16_t)vx << 5);
    reg_d2 = (uint32_t)(int32_t)(int16_t)vx << 5;
}

/* $019154. Type $7C, gone at the animation's end, else slowed by its +$4E (y), +$50 (x). */
void SparkSlowing(uint16_t obj)
{
    if (anim_done(obj)) { free_me(obj); return; }
    wr32((uint16_t)(obj + 0x1C), rd32((uint16_t)(obj + 0x1C)) - (uint32_t)(int32_t)(int16_t)rd16((uint16_t)(obj + 0x4E)));
    wr32((uint16_t)(obj + 0x18), rd32((uint16_t)(obj + 0x18)) - (uint32_t)(int32_t)(int16_t)rd16((uint16_t)(obj + 0x50)));
}

/* $01917A. Type $1CC, gone when +$48 runs out. */
void ShotCountdown(uint16_t obj)
{
    wr16((uint16_t)(obj + 0x48), (uint16_t)(rd16((uint16_t)(obj + 0x48)) - 1));
    if ((int16_t)rd16((uint16_t)(obj + 0x48)) < 0) free_me(obj);
}

/* $019188. Type $230, on the player (shown while the player's mapping is $E8EBA), hit, v_freeze
 * 4. Each frame a ring ($E9584, type $160) into the first 12 shot slots' free one, waving up and
 * down by the frame count (the other way on even frames) and leaving to the side the player's
 * +$48 says. */
void PlayerAura(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 176 on entry, 336 on leaving) */
    uint32_t c = 20 + 24;
    set8((uint16_t)(obj + 2), 7);
    if (rd32(PLAYER_OBJ + 8) != 0x0E8EBA) { clr8((uint16_t)(obj + 2), 7); c += 8 + 20; } else c += 10;
    wr16((uint16_t)(obj + 0x10), rd16(PLAYER_OBJ + 0x10));
    wr16((uint16_t)(obj + 0x14), rd16(PLAYER_OBJ + 0x14));
    c += 20 + 20 + 20;
    if (take_bit((uint16_t)(obj + 0x22), 7)) { wr16(v_freeze, 4); c += 8 + 16; } else c += 10;
    uint16_t s = SHOTS;
    cpu_charge_insn(c + 8 + 4 + 20);
    if (!FindSlotFrom(11, &s)) { cpu_charge_insn(10 + 16); return; }
    wr32((uint16_t)(s + 8), 0x0E9584);
    cpu_charge_insn(12 + 24 + 20);
    Spark160(s);
    c = 20 + 12 + 12 + 16 + 8 + 14 + 4 + 14 + 16 + 4 + 16 + 12 + 12 + 20 + 12 + 24 + 16;
    wr8((uint16_t)(s + 0x20), rd8((uint16_t)(obj + 0x20)));
    uint16_t a = (uint16_t)(rd16(v_gameFrames) << 5) & 0x1FE;
    uint32_t v = (uint32_t)(int32_t)(int16_t)rom16(SINE_TABLE - 0x80 + a) << 3;
    wr32((uint16_t)(s + 0x1C), v);
    uint16_t dy = (uint16_t)(v >> 16);
    if (!(rd8(v_gameFrames + 1) & 1)) {
        dy = (uint16_t)(0 - dy);
        wr32((uint16_t)(s + 0x1C), 0 - rd32((uint16_t)(s + 0x1C)));
        c += 8 + 4 + 24;
    } else c += 10;
    wr16((uint16_t)(s + 0x14), (uint16_t)(dy + rd16((uint16_t)(obj + 0x14))));
    wr16((uint16_t)(s + 0x10), rd16((uint16_t)(obj + 0x10)));
    int left = (int16_t)rd16(PLAYER_OBJ + 0x48) < 0;
    wr32((uint16_t)(s + 0x18), left ? 0x0A0000u : 0xFFF60000u);
    cpu_charge_insn(c + (left ? 10 : 8));
}

/* $019232. Type $9C, +$1C's word up one, gone when +$48 runs out. */
void ShotRise(uint16_t obj)
{
    wr16((uint16_t)(obj + 0x1C), (uint16_t)(rd16((uint16_t)(obj + 0x1C)) + 1));
    ShotCountdown(obj);
}

/* $018C1E. Type $26C, gone. */
void ShotGone(uint16_t obj) { free_me(obj); }

/* $019244. The 17 shot slots cleared. */
void ClearShots(void) { ClearSlots(SHOTS, 16); }

/* $01924C. The first 16. */
void ClearShots16(void) { ClearSlots(SHOTS, 15); }

/* $01925A. count + 1 slots from slot cleared. */
void ClearSlots(uint16_t slot, uint16_t count)
{
    /* the slots cleared inline (the 68000's times, 24 move.l d0,(a0)+ and dbf, 298 a slot), not by
     * ClearSlot's call, ClearSlot's cost on top of this routine's median doubled the time */
    uint32_t c = 4 + 16 + 4;
    do {
        for (int k = 0; k < 0x60; k += 4) wr32((uint16_t)(slot + k), 0);
        slot = (uint16_t)(slot + 0x60);
        c += 24 * 12 + 10;
    } while (count-- != 0);
    cpu_charge_insn(c);
}

/* $01C042. The first free slot of count + 1 from *slot, 1 and *slot it, 0 and *slot past them. */
int FindSlotFrom(uint16_t count, uint16_t *slot)
{
    /* (its loop branches back to its entry, its cost, 34, is a pass's, the rest charged here) */
    uint16_t a = *slot;
    for (int pass = 0;; pass++) {
        if (pass) cpu_charge(34);
        if (!rd16(a)) { *slot = a; return 1; }
        a = (uint16_t)(a + 0x60);
        if (count-- == 0) break;
    }
    *slot = a;
    return 0;
}

/* $01C03C. A free one of the 7 piece slots from $C320. */
int FindPieceSlot(uint16_t *slot)
{
    *slot = 0xC320;
    return FindSlotFrom(6, slot);
}
