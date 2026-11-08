/* Stage 18's hazards, the bobbers (type $3DC) that rise and fall on the ground, and the worms
 * (type $448), a head with twelve segments that follow it, tumbling along the ground, bouncing
 * at 5 a frame and turning at the arena's sides, shot enough (its health and theirs under
 * $CE0) it breaks up into health pickups. Alien Soldier's instructions, routine by routine. */
#include "game.h"

#define WORM_ARTS 0x030028u         /* 12 longs, the segments' arts at the start */
#define WORM_TABLES 0x030058u       /* 12 words, each segment's art table (read as longs) */
#define WORM_ART_TABLES 0x030070u   /* longs by +$54, the segment's table of 16 rotated arts */
#define WORM_HEAD_ARTS 0x03007Cu    /* $10 longs, the head's rotated arts */
#define WORM_ATTRS 0x03013Cu        /* $10 words, the attributes by direction */

#define DONE(obj) wr16(O(obj, 2), 0x1000)

/* ---- the bobbers ---- */

/* $02FDAA. Type $3DC, behind, with the shots' priority. Set up (state 2), a disc (a mine
 * before stage 12), its y kept (+$52). Rising by 1 to 6 while bit 0 of +6 is set, else down to
 * 0 (+$50). With bit 0 of +$5F, deleted left of x $70, without it (unseen) it follows the
 * player's x, speeding up by $1200 a frame to 2 and slowing within $10. */
void Bobber(uint16_t obj)
{
    clr8(O(obj, 0xE), 7);
    wr16(O(obj, 0xE), rd16(O(obj, 0xE)) | rd16(v_shotPriority));
    if (!rd16(O(obj, 4))) {
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        wr16(O(obj, 2), 0xCD00);
        wr32(O(obj, 8), 0x1B1090);
        wr16(O(obj, 0xE), 0x4470);
        if (rd16(v_stage) < 0x18) {
            wr32(O(obj, 8), 0x1A0CD0);
            wr16(O(obj, 0xE), 0x4000);
        }
        wr8(O(obj, 0x21), 0x20);
        wr16(O(obj, 0x46), 2);
        wr32(O(obj, 0x28), 0xFFE00020);
        wr16(O(obj, 0x4C), rd16(O(obj, 0x10)));
        wr16(O(obj, 0x4E), rd16(O(obj, 0x14)));
        wr16(O(obj, 0x52), rd16(O(obj, 0x4E)));
    }
    if (bit8(O(obj, 6), 0)) {
        clr8(O(obj, 6), 0);
        if ((int16_t)(rd16(O(obj, 0x50)) - 6) < 0) wr16(O(obj, 0x50), (uint16_t)(rd16(O(obj, 0x50)) + 1));
    } else {
        wr16(O(obj, 0x50), (uint16_t)(rd16(O(obj, 0x50)) - 1));
        if ((int16_t)rd16(O(obj, 0x50)) < 0) wr16(O(obj, 0x50), 0);
    }
    wr16(O(obj, 0x14), (uint16_t)(rd16(O(obj, 0x50)) + rd16(O(obj, 0x52))));
    if (bit8(O(obj, 0x5F), 0)) {
        if ((int16_t)(rd16(O(obj, 0x10)) - 0x70) < 0) set8(O(obj, 2), 4);
        return;
    }
    int16_t d = (int16_t)(rd16(PLAYER_OBJ + 0x10) - rd16(O(obj, 0x10)));
    int16_t size = d < 0 ? (int16_t)-d : d;
    int32_t v = (int32_t)rd32(O(obj, 0x18));
    if ((int16_t)(size - 0x10) < 0) {
        int32_t a = v < 0 ? -v : v;
        if (a < 0x2000) { wr32(O(obj, 0x18), 0); return; }
        if (v < 0) wr32(O(obj, 0x18), (uint32_t)(v + 0x1200));
        else wr32(O(obj, 0x18), (uint32_t)(v - 0x1200));
        return;
    }
    if (d >= 0) {
        if ((int16_t)rd16(O(obj, 0x18)) >= 0 && (int16_t)(rd16(O(obj, 0x18)) - 2) >= 0) { wr32(O(obj, 0x18), 0x20000); return; }
        wr32(O(obj, 0x18), (uint32_t)(v + 0x1200));
        return;
    }
    if ((int16_t)rd16(O(obj, 0x18)) < 0 && (int16_t)(rd16(O(obj, 0x18)) + 2) < 0) { wr32(O(obj, 0x18), 0xFFFE0000); return; }
    wr32(O(obj, 0x18), (uint32_t)(v - 0x1200));
}

/* ---- the worms ---- */

/* $02FFE4. The head's (or a segment's) set-up, $100 hit points ($104 on the harder
 * difficulties), $28 damage, the boxes. */
void WormHeadInit(uint16_t obj)
{
    wr16(O(obj, 2), 0xCD00);
    wr16(O(obj, 0xE), 0x380);
    wr8(O(obj, 0x20), 0x20);
    wr8(O(obj, 0x21), 0xC0);
    wr32(O(obj, 0x2C), 0xF808F808);
    wr32(O(obj, 0x28), 0xF010F010);
    wr16(O(obj, 0x26), 0x28);
    wr16(O(obj, 0x24), 0x100);
    if (!rd16(v_difficulty)) return;
    wr16(O(obj, 0x24), 0x104);
}

/* $02FFE0. The state on, then WormHeadInit. */
void WormSegmentStart(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    WormHeadInit(obj);
}

/* loc_301E6, a bounce, up at 5 a frame, its y kept (+$4C), 6 frames to pass on, right at 2
 * from left of the arena's x $4C0 (every other time, +$5A), else left */
static void worm_bounce(uint16_t obj)
{
    wr32(O(obj, 0x1C), 0xFFFB0000);
    wr32(O(obj, 0x4C), rd32(O(obj, 0x14)));
    wr16(O(obj, 0x52), 6);
    if ((uint16_t)(rd16(O(obj, 0x10)) + rd16(v_camX)) < 0x4C0) {
        wr16(O(obj, 0x5A), rd16(O(obj, 0x5A)) ^ 1);
        if (!rd16(O(obj, 0x5A))) {
            wr32(O(obj, 0x18), 0x20000);
            wr32(O(obj, 0x48), rd32(O(obj, 0x18)));
            return;
        }
    }
    wr32(O(obj, 0x18), 0xFFFE0000);
    wr32(O(obj, 0x48), rd32(O(obj, 0x18)));
}

/* $02FF1C. State 0, the head set up, hidden at first, with a +$5E, nothing until the player
 * is past its x less $20, and it starts the other way (+$5A). Twelve segments (type $448,
 * +$50 1, $100 hit points) in free or spare slots, each the next of the one before (+$44),
 * with their arts and art tables, all shown, the last ending the chain, the head's art and
 * its first bounce (state 2). */
void WormInit(uint16_t obj)
{
    WormHeadInit(obj);
    wr16(O(obj, 2), 0xD00);
    wr8(O(obj, 0x21), 0);
    wr16(O(obj, 0x5A), 0);
    if (rd16(O(obj, 0x5E))) {
        if ((uint16_t)(rd16(O(obj, 0x10)) + 0x20) >= rd16(PLAYER_OBJ + 0x10)) return;
        wr16(O(obj, 0x5A), 1);
    }
    uint16_t before = obj;
    wr16(O(obj, 2), 0x1000);
    for (int i = 11; i >= 0; i--) {
        uint16_t slot, type;
        if (!FreeOrSpareSlot(&slot, &type)) return;
        wr16(O(slot, 2), 0x1000);
        wr16(slot, 0x448);
        wr16(O(slot, 0x50), 1);
        wr16(O(slot, 0x24), 0x100);
        wr16(O(before, 0x44), slot);
        wr16(O(slot, 0x10), rd16(O(before, 0x10)));
        wr16(O(slot, 0x14), rd16(O(before, 0x14)));
        wr16(O(slot, 4), 0);
        wr32(O(slot, 0x54), rom32(WORM_TABLES + 2 * i));
        wr32(O(slot, 8), rom32(WORM_ARTS + 4 * i));
        before = slot;
    }
    wr16(O(obj, 2), 0xD00);
    uint16_t o = obj;
    for (int i = 0; i < 12; i++) {
        o = rd16(O(o, 0x44));
        wr16(O(o, 2), 0xCD00);
    }
    wr16(O(before, 0x44), 0);
    wr16(O(obj, 0x54), 0);
    WormSegmentStart(obj);
    wr32(O(obj, 8), 0xEB4A6);
    worm_bounce(obj);
}

/* $030258. A spark (`spark`) from the worm's place at 8 times the sines of a random angle of
 * the upper half. */
void WormSparkFly(uint16_t obj, uint16_t spark)
{
    wr32(O(spark, 0x10), rd32(O(obj, 0x10)));
    wr32(O(spark, 0x14), rd32(O(obj, 0x14)));
    uint16_t sy;
    uint16_t sx = SineXY((uint16_t)((Random() & 0xFE) + 0x100), &sy);
    wr32(O(spark, 0x18), (uint32_t)((int32_t)(int16_t)sx << 3));
    wr32(O(spark, 0x1C), (uint32_t)((int32_t)(int16_t)sy << 3));
}

/* $030230. While passing a bounce on (+$52), a spark of dust (Spark88) flying off. */
void WormSparkle(uint16_t obj)
{
    if (!rd16(O(obj, 0x52))) return;
    uint16_t slot, type;
    if (!FreeSlot28Down(&slot, &type)) return;
    wr32(O(slot, 8), 0xEB566);
    Spark88(slot);
    wr16(O(slot, 0xE), 0x380);
    WormSparkFly(obj, slot);
}

/* $030288. The bounce passed to the next segment (+$44) when +$52 runs out, its x speed, the
 * y of the bounce, up at 5 a frame, 6 frames to pass it on. */
void WormPass(uint16_t obj)
{
    if (!rd16(O(obj, 0x52))) return;
    wr16(O(obj, 0x52), (uint16_t)(rd16(O(obj, 0x52)) - 1));
    if (rd16(O(obj, 0x52))) return;
    if (!rd16(O(obj, 0x44))) return;
    uint16_t next = rd16(O(obj, 0x44));
    wr32(O(next, 0x18), rd32(O(obj, 0x48)));
    wr32(O(next, 0x48), rd32(O(obj, 0x48)));
    wr32(O(next, 0x14), rd32(O(obj, 0x4C)));
    wr32(O(next, 0x4C), rd32(O(obj, 0x4C)));
    wr32(O(next, 0x1C), 0xFFFB0000);
    wr16(O(next, 0x52), 6);
}

/* $030402. The direction of the speeds as an index of 16 (times 4), by the x speed's sign and
 * the y speed against 1 and 4 a frame. -> d0.w */
uint16_t WormDirection(uint16_t obj)
{
    int32_t dy = (int32_t)rd32(O(obj, 0x1C));
    if ((int32_t)rd32(O(obj, 0x18)) >= 0) {
        if (dy < 0) {
            dy = -dy;
            if ((uint32_t)dy >= 0x40000) return 0x18;
            if ((uint32_t)dy >= 0x10000) return 0x1C;
            return 0;
        }
        if ((uint32_t)dy >= 0x40000) return 8;
        if ((uint32_t)dy >= 0x10000) return 4;
        return 0;
    }
    if (dy < 0) {
        dy = -dy;
        if ((uint32_t)dy >= 0x40000) return 0x18;
        if ((uint32_t)dy >= 0x10000) return 0x14;
        return 0x10;
    }
    if ((uint32_t)dy >= 0x40000) return 8;
    if ((uint32_t)dy >= 0x10000) return 0xC;
    return 0x10;
}

/* $0303F0. The direction, $20 on (the mirrored half) when moving left. -> d0.w */
uint16_t WormHeading(uint16_t obj)
{
    uint16_t d = WormDirection(obj);
    if ((int32_t)rd32(O(obj, 0x18)) >= 0) return d;
    return (uint16_t)(d + 0x20);
}

/* the art and attribute for a direction from a table of rotated arts */
static void worm_art(uint16_t obj, uint32_t table, uint16_t d)
{
    wr16(O(obj, 0x58), d);
    wr32(O(obj, 8), rom32(table + d));
    wr16(O(obj, 0xE), rom16(WORM_ATTRS + (d >> 1)));
}

/* loc_3038E, a spark (Spark88) flying off */
static void worm_dust(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeOrSpareSlot(&slot, &type)) return;
    wr32(O(slot, 8), 0xE953C);
    Spark88(slot);
    WormSparkFly(obj, slot);
}

/* $03015C. State 2, the head, dust, the bounce passed on, falling by $2000 a frame, its art by
 * its heading. On the ground, sound $EC, up to the cell's top and a bounce. Off the left or
 * below y $200, the head and every segment gone. */
void WormRun(uint16_t obj)
{
    WormSparkle(obj);
    WormPass(obj);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x2000);
    worm_art(obj, WORM_HEAD_ARTS, WormHeading(obj));
    uint16_t x = 0, y = 0, word;
    if (!TileNear(obj, &x, &y, &word)) {
        if ((int16_t)rd16(O(obj, 0x10)) >= 0 && rd16(O(obj, 0x14)) < 0x200) return;
        DONE(obj);
        uint16_t o = rd16(O(obj, 0x44));
        if (!o) return;
        for (int i = 0; i < 12; i++) {
            DONE(o);
            if (!rd16(O(o, 0x44))) return;
            o = rd16(O(o, 0x44));
        }
        return;
    }
    QueueSoundUnless2(0xEC);
    AlignUp(obj, y);
    worm_bounce(obj);
}

/* $03034A. Speeds 8 times the sines of a random angle of the upper half. -> d0, d1 */
uint32_t WormFling(uint32_t *dy)
{
    uint16_t sy;
    uint16_t sx = SineXY((uint16_t)((Random() & 0xFE) + 0x100), &sy);
    *dy = (uint32_t)((int32_t)(int16_t)sy << 3);
    return (uint32_t)((int32_t)(int16_t)sx << 3);
}

/* $0302CC. State 4, broken, the head flung off, no hits, a health pickup, each segment leaves
 * a pickup (DropHealthMaybe $FF) and is flung off too (state 4), its dust from +$56 ($A, $14,
 * ...) frames, sound $C1, state 6. */
void WormBreak(uint16_t obj)
{
    uint32_t dx, dy;
    dx = WormFling(&dy);
    wr32(O(obj, 0x18), dx);
    wr32(O(obj, 0x1C), dy);
    wr16(O(obj, 0x56), 0);
    wr8(O(obj, 0x21), 0);
    DropHealthMaybeHere(obj, 0);
    uint16_t phase = 0xA, o = rd16(O(obj, 0x44));
    for (int i = 0; i < 12; i++) {
        uint16_t slot, type;
        if (FreeSlot28Down(&slot, &type)) {
            DropHealthMaybe(slot, 0xFF);
            wr16(O(slot, 0x10), rd16(O(o, 0x10)));
            wr16(O(slot, 0x14), rd16(O(o, 0x14)));
        }
        dx = WormFling(&dy);
        wr32(O(o, 0x18), dx);
        wr32(O(o, 0x1C), dy);
        wr16(O(o, 0x56), phase);
        wr16(O(o, 4), 4);
        wr8(O(o, 0x21), 0);
        phase = (uint16_t)(phase + 0xA);
        o = rd16(O(o, 0x44));
    }
    QueueSoundUnless2(0xC1);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $0303B8. A segment tumbling, its art table (+$54), the direction (+$58) turning by 4 within
 * its half. */
void WormTumble(uint16_t obj)
{
    uint32_t table = rom32(WORM_ART_TABLES + rd16(O(obj, 0x54)));
    uint16_t d = rd16(O(obj, 0x58));
    d = (uint16_t)((d & 0x20) | ((d + 4) & 0x1C));
    worm_art(obj, table, d);
}

/* $030366. State 6 (the head) and 4 (a segment), flung off, tumbling, falling by $2000 a
 * frame, dust every $20 frames (from +$56), and gone on the ground with a last puff. */
void WormFall(uint16_t obj)
{
    WormTumble(obj);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x2000);
    uint16_t x = 0, y = 0, word;
    if (TileNear(obj, &x, &y, &word)) {
        DONE(obj);
        worm_dust(obj);
        return;
    }
    wr16(O(obj, 0x56), (uint16_t)(rd16(O(obj, 0x56)) + 1));
    if (rd16(O(obj, 0x56)) & 0x1F) return;
    worm_dust(obj);
}

/* $0304A4. A segment's state 0, WormSegmentStart. */
void WormSegmentInit(uint16_t obj)
{
    WormSegmentStart(obj);
}

/* $0304A8. A segment's state 2, once moving, the bounce passed on, falling by $2000 a frame,
 * its art by its heading. */
void WormSegmentRun(uint16_t obj)
{
    if (!rd32(O(obj, 0x18))) return;
    WormPass(obj);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x2000);
    worm_art(obj, rom32(WORM_ART_TABLES + rd16(O(obj, 0x54))), WormHeading(obj));
}

/* $02FED4. Type $448, a segment (+$50) runs its state (the table at $3049E). The head in state
 * 2 with its and its segments' health under $CE0 breaks (state 4), its state (the table at
 * $2FF14). */
void Worm(uint16_t obj)
{
    if (rd16(O(obj, 0x50))) { BossStateRel(obj, 0x03049E); return; }
    if (rd16(O(obj, 4)) == 2) {
        uint16_t sum = rd16(O(obj, 0x24)), o = rd16(O(obj, 0x44));
        for (int i = 0; i < 12; i++) {
            sum = (uint16_t)(sum + rd16(O(o, 0x24)));
            o = rd16(O(o, 0x44));
        }
        if (sum < 0xCE0) wr16(O(obj, 4), 4);
    }
    BossStateRel(obj, 0x02FF14);
}
