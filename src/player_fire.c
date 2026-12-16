/* The player's shots fired, PlayerFire (the end of the aimed looks) places the shot by the aim
 * and runs the weapon state's firing routine (the table at $17F24), each takes a free slot of
 * the first 8 ($BFC0-$C2C0), spends the slot's gauge (+$10 of the weapon slot, less in the
 * held mode and on the easier difficulties) and gives the shot its speeds by the aim (the
 * angle tables $184D8 and the weapon's). An empty gauge fires the weak shot (FireEmpty). */
#include "game.h"

#define NO_CHARGE 0xFFFFFFFFu            /* fire_empty_timed, the caller's own cost has this part */

#define P(o) ((uint16_t)(obj + (o)))

#define AIM_ANGLES  0x0184D8u    /* 8 bytes, the aim's angle, $10 a step */
#define SPARK_SPEEDS 0x019632u   /* longs, 8 y speeds, 8 x speeds at +$20 */
#define WEAK_SPEEDS 0x0193B2u    /* the weak shot's */
#define SINE_TABLE  0x01B514u

/* a free slot of the first 8 shots (tst.w (a0), beq, dbf), 1 and *slot */
static int free_shot(uint16_t *slot)
{
    uint16_t a = SHOTS;
    for (int n = 7; n >= 0; n--, a = (uint16_t)(a + 0x60)) {
        if (!rd16(a)) { *slot = a; return 1; }
    }
    return 0;
}

static void tint(uint16_t level, uint8_t flags, uint8_t speed)
{
    wr16(v_tintLevel, level);
    wr8(v_tintFlags, flags);
    wr8(v_tintSpeed, speed);
}

/* the gauge spent, `held` less unless the held mode, then `cost` (`easy` on the easiest
 * difficulty's byte), to 0 at least */
static void spend(uint16_t slot, uint16_t held, uint16_t cost, uint16_t easy)
{
    if (!rd16(v_shotMode)) wr16((uint16_t)(slot + 0x10), (uint16_t)(rd16((uint16_t)(slot + 0x10)) - held));
    uint16_t d = rd8(v_difficulty) ? cost : easy;
    wr16((uint16_t)(slot + 0x10), (uint16_t)(rd16((uint16_t)(slot + 0x10)) - d));
    if ((int16_t)rd16((uint16_t)(slot + 0x10)) < 0) wr16((uint16_t)(slot + 0x10), 0);
}

/* the shot's vitality (+$26), `n`, `easy` on the easiest difficulty */
static void vitality(uint16_t shot, uint16_t n, uint16_t easy)
{
    wr16((uint16_t)(shot + 0x26), n);
    if (!rd16(v_difficulty)) wr16((uint16_t)(shot + 0x26), easy);
}

/* the player's bucket less 4 */
static void bucket(uint16_t shot, uint16_t obj)
{
    wr8((uint16_t)(shot + 0x20), (uint8_t)(rd8(P(0x20)) - 4));
}

/* loc_18846. The weak shot of an empty gauge, on even frames, a free slot, Spark160, type
 * $334 ($E9738), vitality 1, at the aim's place moved at random within 8, its speeds half the
 * table's ($193B2) by the aim, x plus v_scriptEndSpeed, sound $D3 on frames with bit 1
 * clear. */
static void fire_empty_timed(uint16_t obj, uint16_t x, uint16_t y, uint16_t aim, uint32_t c);

/* for the routines whose cost (their median) has this part's time already */
static void fire_empty(uint16_t obj, uint16_t x, uint16_t y, uint16_t aim) { fire_empty_timed(obj, x, y, aim, NO_CHARGE); }

static void fire_empty_timed(uint16_t obj, uint16_t x, uint16_t y, uint16_t aim, uint32_t c)
{
    int timed = c != NO_CHARGE;                           /* (FireRanger, its cycles counted by instruction) */
    if (!timed) c = 0;
    c += 16;
    if (bit8(v_gameFrames + 1, 0)) { if (timed) cpu_charge_insn(c + 10 + 16); return; }
    c += 8 + 8 + 4;
    uint16_t a;
    if (!free_shot(&a)) { if (timed) cpu_charge_insn(c + 8 * (8 + 8 + 8) + 7 * 10 + 14 + 16); return; }
    c += (uint32_t)((a - SHOTS) / 0x60) * (8 + 8 + 8 + 10) + 8 + 10;
    x = (uint16_t)(x + (uint16_t)((rd8(v_random) & 0xF) - 8));
    y = (uint16_t)(y + (uint16_t)((rd8((uint16_t)(v_random + 1)) & 0xF) - 8));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | y;
    wr16((uint16_t)(a + 0x10), x);
    wr16((uint16_t)(a + 0x14), y);
    c += 12 + 8 + 4 + 4 + 12 + 8 + 4 + 4 + 12 + 12 + 20;
    Spark160(a);
    wr16(a, 0x334);
    wr32((uint16_t)(a + 8), 0x0E9738);
    wr8((uint16_t)(a + 0x21), 0x40);
    wr8((uint16_t)(a + 0x23), 0);
    wr16((uint16_t)(a + 0x26), 1);
    bucket(a, obj);
    uint16_t i = rom8(AIM_ANGLES + aim) & 0x7C;
    wr32((uint16_t)(a + 0x1C), (uint32_t)((int32_t)rom32(WEAK_SPEEDS + i) >> 1));
    wr32((uint16_t)(a + 0x18), (uint32_t)((int32_t)rom32(WEAK_SPEEDS + 0x20 + i) >> 1) + rd32(v_scriptEndSpeed));
    c += 12 + 24 + 16 + 16 + 16 + 20 + 16 + 12 + 14 + 8 + 12 + 18 + 18 + 10 + 10 + 16 + 18 + 16 + 16;
    if (bit8(v_gameFrames + 1, 1)) { if (timed) cpu_charge_insn(c + 10 + 16); return; }
    if (timed) cpu_charge_insn(c + 8 + 8 + 20);
    QueueSoundUnless2(0xD3);
    if (timed) cpu_charge_insn(16);              /* rts */
}

/* $017F42. The Buster's shot (state 2), every 3 frames (v_weaponTimer 2) a free slot, the
 * screen tinted ($80, all), the gauge spent (2 held, then 2 or 1), type $268 (ShotTimedHit,
 * the list $2ADD0), vitality 3 (4 at the easiest), the homing word kept at +$5E, the speeds
 * from $19812 by the aim (x plus 4 times v_scriptEndSpeed) at +$4C, the aim's look index at
 * +$5C, sound $B5. */
void FireBuster(uint16_t obj, uint16_t x, uint16_t y, uint16_t aim, uint16_t slot)
{
    /* charged by instruction (the 68000's times) */
    if (!rd16((uint16_t)(slot + 0x10))) { fire_empty_timed(obj, x, y, aim, 12 + 10); return; }
    if ((int16_t)rd16(v_weaponTimer) >= 0) { cpu_charge_insn(12 + 12 + 12 + 10 + 16); return; }
    wr16(v_weaponTimer, 2);
    uint32_t c = 12 + 12 + 12 + 8 + 16 + 8 + 4;
    uint16_t a;
    if (!free_shot(&a)) { cpu_charge_insn(c + 8 * (8 + 8 + 8) + 7 * 10 + 14 + 16); return; }
    c += (uint32_t)((a - SHOTS) / 0x60) * (8 + 8 + 8 + 10) + 8 + 10;
    c += 16 + 16 + 16 + 12 + (rd16(v_shotMode) ? 10 : 8 + 16) + 8 + 12 + (rd8(v_difficulty) ? 10 : 8 + 8) + 16;
    {
        uint16_t g = (uint16_t)(rd16((uint16_t)(slot + 0x10)) - (rd16(v_shotMode) ? 0 : 2) - (rd8(v_difficulty) ? 2 : 1));
        c += (int16_t)g < 0 ? 8 + 16 : 10;
    }
    c += 12 + 12 + 12 + 24 + 24 + 16 + 16 + 12 + (rd16(v_difficulty) ? 10 : 8 + 16)
       + 20 + 16 + 20 + 12 + 14 + 8 + 12 + 18 + 18 + 16 + 16 + 12 + 8 + 16 + 4 + 8 + 12 + 12 + 8 + 20;
    cpu_charge_insn(c);
    tint(0x80, 0xE0, 4);
    spend(slot, 2, 2, 1);
    wr16((uint16_t)(a + 0x10), x);
    wr16((uint16_t)(a + 0x14), y);
    wr16(a, 0x268);
    wr32((uint16_t)(a + 0x48), SYM_BusterShotHit);
    wr32((uint16_t)(a + 0x54), 0x02ADD0);
    wr16((uint16_t)(a + 2), 0x8C80);
    vitality(a, 3, 4);
    bucket(a, obj);
    wr16((uint16_t)(a + 0x5E), rd16(v_homingTable));
    uint16_t i = rom8(AIM_ANGLES + aim) & 0x7C;
    wr32((uint16_t)(a + 0x4C), rom32(0x019812u + i));
    wr32((uint16_t)(a + 0x50), rom32(0x019832u + i) + (rd32(v_scriptEndSpeed) << 2));
    wr16((uint16_t)(a + 0x5C), (uint16_t)(((i + 8) & 0x70) >> 3));
    QueueSoundUnless2(0xB5);
    cpu_charge_insn(16);                         /* rts */
}

/* $018026. The Buster's shot hit (its +$48), type $14 (ShotKnock), the look by +$5C (the
 * tables at $1805C), then the slot $300 above it at its place scattered (ScatterPiece). */
void BusterShotHit(uint16_t obj)
{
    /* charged by instruction (move.w #,(a5) 12, move.w #,d16 16, move.b #,d16 16, move.w d16 12,
     * move.w (d8,pc,Xn) 14 and to d16 22, or.w abs.w 12, move.w d0,d16 12, bra.w, loc_18F46
     * movea.w 4, adda.w # 12, move.w d16,d16 20), the median was 224 */
    cpu_charge_insn(12 + 16 + 16 + 16 + 12 + 14 + 12 + 12 + 22 + 22 + 10 + 4 + 12 + 20 + 20);
    wr16(obj, 0x14);
    wr16(P(2), 0x8C80);
    wr8(P(0x21), 0x40);
    wr8(P(0x23), 1);
    uint16_t i = rd16(P(0x5C));
    wr16(P(0xE), rom16(0x01805Cu + i) | rd16(v_shotPriority));
    wr16(P(8), rom16(0x01806Cu + i));
    wr16(P(0xA), rom16(0x01807Cu + i));
    uint16_t other = (uint16_t)(obj + 0x300);
    wr16((uint16_t)(other + 0x10), rd16(P(0x10)));
    wr16((uint16_t)(other + 0x14), rd16(P(0x14)));
    ScatterPiece(other);
}

/* $01823C. One of the Lancer's four, the next slot of *list (the free ones at $A100), type
 * $268 (LancerBoltHit, the list $2ADC8), vitality 1 (2 at the easiest), the speeds from
 * $19632 by the angle at +$4C (x plus 4 times v_scriptEndSpeed), placed twice them on and
 * coming back at an eighth of them, $20 frames. */
void LancerBolt(uint16_t obj, uint16_t x, uint16_t y, uint16_t angle, uint16_t *list)
{
    uint16_t a = rd16(*list);
    *list = (uint16_t)(*list + 2);
    wr16((uint16_t)(a + 0x10), x);
    wr16((uint16_t)(a + 0x14), y);
    wr16(a, 0x268);
    wr32((uint16_t)(a + 0x48), SYM_LancerBoltHit);
    wr32((uint16_t)(a + 0x54), 0x02ADC8);
    wr16((uint16_t)(a + 2), 0x8C80);
    wr8((uint16_t)(a + 0x21), 0);
    vitality(a, 1, 2);
    bucket(a, obj);
    uint32_t vy = rom32(SPARK_SPEEDS + angle), vx = rom32(SPARK_SPEEDS + 0x20 + angle);
    wr32((uint16_t)(a + 0x4C), vy);
    wr32((uint16_t)(a + 0x50), (rd32(v_scriptEndSpeed) << 2) + vx);
    vy <<= 1;
    vx <<= 1;
    wr32((uint16_t)(a + 0x14), rd32((uint16_t)(a + 0x14)) + vy);
    wr32((uint16_t)(a + 0x10), rd32((uint16_t)(a + 0x10)) + vx);
    wr32((uint16_t)(a + 0x1C), (uint32_t)((int32_t)(0 - vy) >> 3));
    wr32((uint16_t)(a + 0x18), (uint32_t)((int32_t)(0 - vx) >> 3));
    wr16((uint16_t)(a + 0x5E), 0x20);
}

/* $0181BE. The Lancer's volley (state 4), with v_weaponTimer out, the free slots listed at
 * $A100 (sound $BF), four or more, the screen tinted ($E0, all), the gauge spent (8 held,
 * then $14 or $12), v_weaponTimer 4, four shots at the aim's angle -$14 and every 8 on. */
void FireLancer(uint16_t obj, uint16_t x, uint16_t y, uint16_t aim, uint16_t slot)
{
    /* charged by instruction, paid before each call (the fit was 246 on entry, 154 on leaving) */
    if (!rd16((uint16_t)(slot + 0x10))) { fire_empty_timed(obj, x, y, aim, 12 + 10); return; }
    if ((int16_t)rd16(v_weaponTimer) >= 0) { cpu_charge_insn(12 + 12 + 12 + 10 + 16); return; }
    uint32_t c = 12 + 12 + 12 + 12 + 8 + 8 + 4 + 4 + 4;   /* (the last dbf's 4 more) */
    uint16_t a = SHOTS, list = 0xA100, n = 0;
    for (int k = 7; k >= 0; k--, a = (uint16_t)(a + 0x60)) {
        c += 8 + 8 + 10;
        if (rd16(a)) { c += 10; continue; }
        c += 8 + 8 + 4;
        wr16(list, a);
        list = (uint16_t)(list + 2);
        n++;
    }
    c += 4;
    if (!n) { cpu_charge_insn(c + 10 + 16); return; }
    cpu_charge_insn(c + 12 + 8 + 20);
    QueueSoundUnless2(0xBF);
    list = 0xA100;
    uint16_t angle = rom8(AIM_ANGLES + aim);
    c = 8 + 8 + 4 + 8 + 4 + 14 + 8;
    if ((int16_t)(n - 4) < 0) { cpu_charge_insn(c + 12 + 16); return; }
    c += 10 + 16 + 16 + 16 + 12;
    tint(0xE0, 0xE0, 4);
    c += rd16(v_shotMode) ? 10 : 8 + 16;
    c += 16 + 8 + 12 + (rd8(v_difficulty) ? 10 : 8 + 8) + 16;
    uint16_t g = (uint16_t)(rd16((uint16_t)(slot + 0x10)) - (rd16(v_shotMode) ? 0 : 8));
    c += (int16_t)(g - (rd8(v_difficulty) ? 0x14 : 0x12)) >= 0 ? 10 : 8 + 16;
    spend(slot, 8, 0x14, 0x12);
    wr16(v_weaponTimer, 4);
    c += 8 + 4;
    angle = (uint16_t)(angle - 0x14);
    for (int k = 3; k >= 0; k--) {
        angle = (uint16_t)((angle + 8) & 0x7C);
        cpu_charge_insn(c + 8 + 8 + 18);
        LancerBolt(obj, x, y, angle, &list);
        c = k ? 10 : 14;
    }
    cpu_charge_insn(c + 16);
}

/* $01830E. The Lancer's shot hit, type $22C (ShotShrink). */
void LancerBoltHit(uint16_t obj)
{
    wr16(obj, 0x22C);
    wr16(P(2), 0x8C80);
    wr8(P(0x21), 0x40);
    wr8(P(0x23), 1);
}

/* $018328. The Flame's shot (state 6), not with the action's low bit 7, the screen tinted
 * ($E0, blue, 8), a free slot, the gauge spent (2 held, then 4 or 3), type $18 (ShotBurst),
 * vitality 3 (4), $10 frames, its speeds from the homing table by the aim's angle (kept at
 * +$56), sound $EB every 4 frames. */
void FireFlame(uint16_t obj, uint16_t x, uint16_t y, uint16_t aim, uint16_t slot)
{
    if (bit8(v_playerAction + 1, 7)) { fire_empty(obj, x, y, aim); return; }
    if (!rd16((uint16_t)(slot + 0x10))) { fire_empty(obj, x, y, aim); return; }
    tint(0xE0, 0x20, 8);
    uint16_t a;
    if (!free_shot(&a)) return;
    spend(slot, 2, 4, 3);
    wr16((uint16_t)(a + 0x10), x);
    wr16((uint16_t)(a + 0x14), y);
    wr16(a, 0x18);
    wr16((uint16_t)(a + 2), 0x8C80);
    wr8((uint16_t)(a + 0x21), 0x40);
    wr8((uint16_t)(a + 0x23), 8);
    vitality(a, 3, 4);
    bucket(a, obj);
    wr16((uint16_t)(a + 0x48), 0x10);
    uint16_t angle = rom8(AIM_ANGLES + aim);
    uint32_t t = rd32(v_homingTable);
    uint32_t vx = bus_rd32(t + 0x20 + angle);
    wr32((uint16_t)(a + 0x1C), bus_rd32(t + angle));
    wr32((uint16_t)(a + 0x18), vx);
    reg_d2 = vx;
    wr16((uint16_t)(a + 0x56), angle);
    if (rd16(v_gameFrames) & 3) return;
    QueueSoundUnless2(0xEB);
}

/* $0183FE. The Ranger's shot (state 8), not with the action's low bit 7, the screen tinted
 * ($E0, blue, $C), every other frame (v_weaponTimer 1) a free slot, the gauge spent (4 held,
 * then 2 or 1), type $6C, vitality 1 (2), the look $A00 / $F4F4, 4 frames, its angle (+$57)
 * the aim's plus a random spread ($184E0), sound $BA from the odd slots. */
void FireRanger(uint16_t obj, uint16_t x, uint16_t y, uint16_t aim, uint16_t slot)
{
    /* charged by instruction (the 68000's times, the callees' time theirs), the median was 140 */
    uint32_t c = 16;
    if (bit8(v_playerAction + 1, 7)) { fire_empty_timed(obj, x, y, aim, c + 10); return; }
    c += 12 + 12;
    if (!rd16((uint16_t)(slot + 0x10))) { fire_empty_timed(obj, x, y, aim, c + 10); return; }
    c += 12 + 16 + 16 + 16 + 12;
    tint(0xE0, 0x20, 0xC);
    if ((int16_t)rd16(v_weaponTimer) >= 0) { cpu_charge_insn(c + 10 + 16); return; }
    c += 12 + 16 + 8 + 4;
    wr16(v_weaponTimer, 1);
    uint16_t a;
    if (!free_shot(&a)) { cpu_charge_insn(c + 8 * (8 + 8 + 8) + 7 * 10 + 14 + 16); return; }
    c += (uint32_t)((a - SHOTS) / 0x60) * (8 + 8 + 8 + 10) + 8 + 10;
    c += 12 + (rd16(v_shotMode) ? 10 : 8 + 16) + 8 + 12 + (rd8(v_difficulty) ? 10 : 8 + 8) + 16;
    c += (int16_t)(rd16((uint16_t)(slot + 0x10)) - (rd16(v_shotMode) ? 0 : 4) - (rd8(v_difficulty) ? 2 : 1)) >= 0 ? 10 : 8 + 16;
    spend(slot, 4, 2, 1);
    wr16(a, 0x6C);
    vitality(a, 1, 2);
    c += 12 + 16 + 12 + (rd16(v_difficulty) ? 10 : 8 + 16);
    wr16((uint16_t)(a + 8), 0xA00);
    wr16((uint16_t)(a + 0xA), 0xF4F4);
    wr16((uint16_t)(a + 0x10), x);
    wr16((uint16_t)(a + 0x14), y);
    wr16((uint16_t)(a + 4), 0);
    wr16((uint16_t)(a + 2), 0x8C80);
    wr8((uint16_t)(a + 0x21), 0x40);
    wr8((uint16_t)(a + 0x23), 0x42);
    wr16((uint16_t)(a + 0x48), 4);
    wr16((uint16_t)(a + 0x56), 0);
    uint8_t angle = (uint8_t)(rom8(0x0184E0u + (rd16(v_random) & 7)) + rom8(AIM_ANGLES + aim));
    wr8((uint16_t)(a + 0x57), angle);
    c += 16 + 16 + 12 + 12 + 16 + 16 + 16 + 16 + 16 + 16 + 12 + 8 + 14 + 14 + 12 + 4 + 10;
    if (!(a & 0x20)) { cpu_charge_insn(c + 10 + 16); return; }
    cpu_charge_insn(c + 8 + 8 + 12);
    QueueSoundUnless2(0xBA);
}

/* $018530. The Force's eight (state $C), every $39 frames (v_weaponTimer $38), with all 8 slots
 * free, the screen tinted ($E0, red and green, 4), the gauge spent ($A held, then $8C), the
 * eight shots (type $60, $8E80, vitality $D or $E, the player's bucket 4 on) at the aim's
 * place, their speeds from $19632 by the aim, the aim's sine and cosine times $27 at +$48 and
 * +$4C, the place's offset from the player at +$58, the look by the aim ($186B0 with
 * v_shotPriority's bit 15), +$5E 1, 4, 7, ..., the art list ($186A0 by the aim) into
 * v_homingArtList, v_homingTarget 0, sound $B4. (The scratch words $8040-$804B keep the
 * speeds and offsets meanwhile.) */
void FireForce(uint16_t obj, uint16_t x, uint16_t y, uint16_t aim, uint16_t slot)
{
    if (!rd16((uint16_t)(slot + 0x10))) { fire_empty(obj, x, y, aim); return; }
    if ((int16_t)rd16(v_weaponTimer) >= 0) return;
    wr16(v_weaponTimer, 0x38);
    uint16_t a = SHOTS;
    for (int k = 7; k >= 0; k--, a = (uint16_t)(a + 0x60)) {
        if (rd16(a)) return;
    }
    tint(0xE0, 0xC0, 4);
    spend(slot, 0xA, 0x8C, 0x8C);
    uint16_t angle = rom8(AIM_ANGLES + aim), i = (uint16_t)(angle << 2);
    wr32(v_scratch, (uint32_t)((int16_t)rom16(SINE_TABLE - 0x80 + i) * 0x27));
    wr32((uint16_t)(v_scratch + 4), (uint32_t)((int16_t)rom16(SINE_TABLE + i) * 0x27));
    wr16(v_bcdOne, (uint16_t)(x - rd16(P(0x10))));
    wr16((uint16_t)(v_bcdOne + 2), (uint16_t)(y - rd16(P(0x14))));
    uint32_t vy = rom32(SPARK_SPEEDS + angle), vx = rom32(SPARK_SPEEDS + 0x20 + angle);
    uint16_t look = (uint16_t)(((angle + 8) & 0x70) >> 3);
    uint16_t pri = rd16(v_shotPriority) & 0x8000, n = 1;
    a = SHOTS;
    for (int k = 7; k >= 0; k--, a = (uint16_t)(a + 0x60), n = (uint16_t)(n + 3)) {
        wr16(a, 0x60);
        wr16((uint16_t)(a + 2), 0x8E80);
        wr16((uint16_t)(a + 0x10), x);
        wr16((uint16_t)(a + 0x14), y);
        wr16((uint16_t)(a + 0x58), rd16(v_bcdOne));
        wr16((uint16_t)(a + 0x5A), rd16((uint16_t)(v_bcdOne + 2)));
        wr32((uint16_t)(a + 0x1C), vy);
        wr32((uint16_t)(a + 0x18), vx);
        wr32((uint16_t)(a + 0x48), rd32(v_scratch));
        wr32((uint16_t)(a + 0x4C), rd32((uint16_t)(v_scratch + 4)));
        wr32((uint16_t)(a + 0x50), 0);
        wr32((uint16_t)(a + 0x54), 0);
        wr16((uint16_t)(a + 0xE), rom16(0x0186B0u + look));
        wr16((uint16_t)(a + 8), rom16(0x0186C0u + look));
        wr16((uint16_t)(a + 0xA), rom16(0x0186D0u + look));
        wr16((uint16_t)(a + 0xE), rd16((uint16_t)(a + 0xE)) | pri);
        wr8((uint16_t)(a + 0x21), 0);
        wr8((uint16_t)(a + 0x23), 4);
        vitality(a, 0xD, 0xE);
        bucket(a, obj);
        wr16((uint16_t)(a + 0x5E), n);
    }
    wr32(v_homingArtList, rom32(0x0186A0u + ((look & 6) << 1)));
    wr16(v_homingTarget, 0);
    QueueSoundUnless2(0xB4);
}

/* $0186E2. The Sword's shot (state $A), the screen tinted ($E0, green, 8), on even frames a
 * free slot, the gauge spent (2 held, then 3 or 2), type $74 at the aim's place (its offset
 * from the player at +$58), the player's +$50 and +$54 cleared, vitality 3 (4), $12 frames,
 * the speeds from the homing table by the aim, the look by the aim ($187EC), sound $B3 on
 * frames with bit 1 clear. */
void FireSword(uint16_t obj, uint16_t x, uint16_t y, uint16_t aim, uint16_t slot)
{
    if (!rd16((uint16_t)(slot + 0x10))) { fire_empty(obj, x, y, aim); return; }
    tint(0xE0, 0x80, 8);
    if (bit8(v_gameFrames + 1, 0)) return;
    uint16_t a;
    if (!free_shot(&a)) return;
    spend(slot, 2, 3, 2);
    wr16((uint16_t)(a + 0x10), x);
    wr16((uint16_t)(a + 0x14), y);
    x = (uint16_t)(x - rd16(P(0x10)));
    y = (uint16_t)(y - rd16(P(0x14)));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | y;
    wr16((uint16_t)(a + 0x58), x);
    wr16((uint16_t)(a + 0x5A), y);
    wr32(P(0x50), 0);
    wr32(P(0x54), 0);
    wr16(a, 0x74);
    wr8((uint16_t)(a + 0x21), 0x40);
    wr8((uint16_t)(a + 0x23), 4);
    vitality(a, 3, 4);
    bucket(a, obj);
    wr16((uint16_t)(a + 0x5E), 0x12);
    uint16_t angle = rom8(AIM_ANGLES + aim);
    uint32_t t = rd32(v_homingTable);
    wr32((uint16_t)(a + 0x1C), bus_rd32(t + angle));
    wr32((uint16_t)(a + 0x18), bus_rd32(t + 0x20 + angle));
    uint16_t look = (uint16_t)((angle & 0x70) >> 3);
    wr16((uint16_t)(a + 0xE), rom16(0x0187ECu + look) | rd16(v_shotPriority));
    wr16((uint16_t)(a + 8), rom16(0x0187FCu + look));
    wr16((uint16_t)(a + 0xA), rom16(0x01880Cu + look));
    if (bit8(v_gameFrames + 1, 1)) return;
    QueueSoundUnless2(0xB3);
}

/* loc_17ED8. The shot, its place from the aim (+$9E) through `offsets` (8 x's, then 8 y's,
 * x mirrored facing right), the action's bit 2 while the gauge holds, then the weapon state's
 * firing routine (the table at $17F24 from $17F3A, states 0 and $E-$14, nothing). */
void PlayerFire(uint16_t obj, uint32_t offsets) { PlayerFireTimed(obj, offsets, 0); }

/* PlayerFire with its own instructions charged when `timed` (from the jmp to it on, the caller's
 * cost not having them) */
void PlayerFireTimed(uint16_t obj, uint32_t offsets, int timed)
{
    uint16_t aim = rd8(P(0x9E));
    int16_t dx = (int8_t)rom8(offsets + aim), dy = (int8_t)rom8(offsets + 8 + aim);
    if (bit8(P(0xE), 3)) dx = (int16_t)-dx;
    uint16_t x = (uint16_t)(dx + rd16(P(0x10))), y = (uint16_t)(dy + rd16(P(0x14)));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | y;
    aim = rom8(0x017F3Au + aim);
    uint16_t slot = (uint16_t)(v_weaponSlots + rd16(v_weaponSlot));
    /* jmp, moveq, move.b, the two reads, ext.w twice, btst, beq.s (neg.w), the adds, the aim's
     * byte, movea.w, adda.w, tst.w, beq.s (bset), move.w, movea.w, adda.l, jmp (a0) */
    uint32_t c = 12 + 4 + 12 + 14 + 14 + 4 + 4 + 16 + (bit8(P(0xE), 3) ? 8 + 4 : 10)
        + 12 + 12 + 14 + 12 + 12 + 12 + (rd16((uint16_t)(slot + 0x10)) ? 8 + 20 : 10) + 12 + 14 + 16 + 8;
    if (rd16((uint16_t)(slot + 0x10))) set8(v_playerAction, 2);
    uint32_t to = 0x017F3Au + rom16(0x017F24u + rd16(v_weaponState));
    if (timed) cpu_charge_insn(to == SYM_FireBuster || to == SYM_FireLancer || to == SYM_FireFlame
        || to == SYM_FireRanger || to == SYM_FireSword || to == SYM_FireForce ? c : c + 16);
    switch (to) {
    case SYM_FireBuster: FireBuster(obj, x, y, aim, slot); return;
    case SYM_FireLancer: FireLancer(obj, x, y, aim, slot); return;
    case SYM_FireFlame: FireFlame(obj, x, y, aim, slot); return;
    case SYM_FireRanger: FireRanger(obj, x, y, aim, slot); return;
    case SYM_FireSword: FireSword(obj, x, y, aim, slot); return;
    case SYM_FireForce: FireForce(obj, x, y, aim, slot); return;
    default: return;                       /* $184D6, an rts */
    }
}
