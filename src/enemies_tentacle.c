/* Stages 10 and 11's hazards, the spitter (type $388) that hops about letting go a spit (type
 * $38C), and the tentacles that rise from the water, an anchor (type $390) with a chain of
 * seven links (type $394) and a head (type $398), each swinging on the one before by an angle
 * and a distance, the links throwing cluster bombs as they rise. Alien Soldier's instructions,
 * routine by routine. */
#include "game.h"

#define SINE_Y 0x01B494u            /* the sine table from -$80, y by the angle, x a quarter on */
#define SPIT_COLOURS 0x031090u      /* 3 words, the spit's attributes, cycled */
#define SPIT_DY 0x031018u           /* 4 longs by +$5E, the spit's y speed, x speed, gravity */
#define SPIT_DX 0x031028u
#define SPIT_GRAVITY 0x031038u

/* loc_30BB8 and the like, nothing */
#define DONE(obj) wr16(O(obj, 2), 0x1000)

/* ---- the spitter ---- */

/* $030D90. Type $388, dead (+$24 negative) in a state under $14, state $14, then its state
 * (the table at $30DB2). */
void Spitter(uint16_t obj)
{
    if (rd16(O(obj, 4)) < 0x14 && (int16_t)rd16(O(obj, 0x24)) < 0) wr16(O(obj, 4), 0x14);
    BossStateRel(obj, 0x030DB2);
}

/* $030DCA. Set up, $64 hit points, up at 3 a frame and left at 1.5. */
void SpitterInit(uint16_t obj)
{
    wr16(O(obj, 2), 0xCF00);
    wr16(O(obj, 0xE), 0x8C2);
    wr32(O(obj, 8), 0xEB356);
    wr8(O(obj, 0x20), 0x3C);
    wr16(O(obj, 0x24), 0x64);
    wr8(O(obj, 0x21), 0xC0);
    wr32(O(obj, 0x2C), 0xFC04FC04);
    wr32(O(obj, 0x28), 0xF010F010);
    wr16(O(obj, 0x26), 0x28);
    wr32(O(obj, 0x1C), 0xFFFD0000);
    wr32(O(obj, 0x18), 0xFFFE8000);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $030E1C. State 2, the hop up, $4000 a frame slower, at its top (a y speed of 0), still,
 * $20 spits to go. */
void SpitterRise(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4000);
    if (rd32(O(obj, 0x1C))) return;
    wr32(O(obj, 0x1C), 0);
    wr32(O(obj, 0x18), 0);
    wr16(O(obj, 0x46), 0x20);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $030E3C. State 4, a spit (type $38C, its +$5E) $18 left and $14 up, off down-right at 4
 * and 3 a frame. */
void SpitterSpit(uint16_t obj)
{
    uint16_t slot, type;
    if (FreeOrSpareSlot(&slot, &type)) {
        wr16(O(slot, 2), 0x8F00);
        wr16(slot, 0x38C);
        wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
        wr16(O(slot, 0x10), (uint16_t)(rd16(O(slot, 0x10)) - 0x18));
        wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
        wr16(O(slot, 0x14), (uint16_t)(rd16(O(slot, 0x14)) - 0x14));
        wr16(O(slot, 0x5E), rd16(O(obj, 0x5E)));
        wr16(O(slot, 4), 0);
    }
    wr32(O(obj, 0x1C), 0x40000);
    wr32(O(obj, 0x18), 0x30000);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $030E86. State 6, back up-left at 4 and 3 a frame, 4 frames. */
void SpitterBack(uint16_t obj)
{
    wr32(O(obj, 0x1C), 0xFFFC0000);
    wr32(O(obj, 0x18), 0xFFFD0000);
    wr16(O(obj, 0x44), 4);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $030EA2. State 8, still, after the 4 frames, another spit (state 4) until $20 are out, then
 * state $A. */
void SpitterPause(uint16_t obj)
{
    wr32(O(obj, 0x1C), 0);
    wr32(O(obj, 0x18), 0);
    wr16(O(obj, 0x44), (uint16_t)(rd16(O(obj, 0x44)) - 1));
    if (rd16(O(obj, 0x44))) return;
    wr16(O(obj, 0x46), (uint16_t)(rd16(O(obj, 0x46)) - 1));
    if (rd16(O(obj, 0x46))) { wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 4)); return; }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $030EC4. State $A, down-right at 3 and 1.5 a frame. */
void SpitterDrop(uint16_t obj)
{
    wr32(O(obj, 0x1C), 0x30000);
    wr32(O(obj, 0x18), 0x18000);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $030EDA. State $C, the fall, $4000 a frame slower, stopped, $20 frames (state $E). */
void SpitterFall(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) - 0x4000);
    if (rd32(O(obj, 0x1C))) return;
    wr32(O(obj, 0x18), 0);
    wr16(O(obj, 0x46), 0x20);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $030EF6. State $E, leftwards, $A00 a frame more, $20 frames, then $40 (state $10). */
void SpitterSwayLeft(uint16_t obj)
{
    wr32(O(obj, 0x18), rd32(O(obj, 0x18)) - 0xA00);
    wr16(O(obj, 0x46), (uint16_t)(rd16(O(obj, 0x46)) - 1));
    if (rd16(O(obj, 0x46))) return;
    wr16(O(obj, 0x46), 0x40);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $030F12. State $10, rightwards, $A00 a frame more, $40 frames, then $20 (state $12). */
void SpitterSwayRight(uint16_t obj)
{
    wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + 0xA00);
    wr16(O(obj, 0x46), (uint16_t)(rd16(O(obj, 0x46)) - 1));
    if (rd16(O(obj, 0x46))) return;
    wr16(O(obj, 0x46), 0x20);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $030F2E. State $12, leftwards again, $20 frames, then the hop (state 2). */
void SpitterSwayBack(uint16_t obj)
{
    wr32(O(obj, 0x18), rd32(O(obj, 0x18)) - 0xA00);
    wr16(O(obj, 0x46), (uint16_t)(rd16(O(obj, 0x46)) - 1));
    if (rd16(O(obj, 0x46))) return;
    wr32(O(obj, 0x1C), 0xFFFD0000);
    wr32(O(obj, 0x18), 0xFFFE8000);
    wr16(O(obj, 4), 2);
}

/* $030F56. State $14, dead, falling from half a pixel a frame. */
void SpitterDie(uint16_t obj)
{
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0x8000);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $030F68. State $16, sparks every fourth frame, gone from y $180. */
void SpitterDead(uint16_t obj)
{
    SpitterSparks(obj);
    if (rd16(O(obj, 0x14)) < 0x180) return;
    DONE(obj);
}

/* $030F7E. Every fourth frame, a spark flying off (TentacleSpark), never downwards. */
void SpitterSparks(uint16_t obj)
{
    if (rd16(v_vblankCount) & 3) return;
    uint16_t slot, type;
    if (!FreeSlot28Down(&slot, &type)) return;
    TentacleSpark(obj, slot);
    if ((int32_t)rd32(O(slot, 0x1C)) < 0) return;
    wr32(O(slot, 0x1C), (uint32_t)-(int32_t)rd32(O(slot, 0x1C)));
}

/* ---- the spit ---- */

/* $030FA6. Type $38C, its state (the table at $30FB2). */
void Spit(uint16_t obj)
{
    BossStateRel(obj, 0x030FB2);
}

/* $031076. The next of the three colours (+$40 by 2 round 6) as the attribute. */
void SpitColour(uint16_t obj)
{
    uint16_t i = (uint16_t)(rd16(O(obj, 0x40)) + 2);
    if (i >= 6) i = 0;
    wr16(O(obj, 0x40), i);
    wr16(O(obj, 0xE), rom16(SPIT_COLOURS + i));
}

/* $030FB6. Set up, a random first colour, $800 hit points, the speeds and gravity by +$5E. */
void SpitInit(uint16_t obj)
{
    wr16(O(obj, 0x40), (uint16_t)(Random() & 6));
    SpitColour(obj);
    wr16(O(obj, 8), 0xA00);
    wr16(O(obj, 0xA), 0xF4F4);
    wr8(O(obj, 0x20), 0x40);
    wr16(O(obj, 0x24), 0x800);
    wr8(O(obj, 0x21), 0xC0);
    wr32(O(obj, 0x2C), 0xFC04FC04);
    wr32(O(obj, 0x28), 0xF010F010);
    wr16(O(obj, 0x26), 0x28);
    uint16_t k = rd16(O(obj, 0x5E));
    wr32(O(obj, 0x1C), rom32(SPIT_DY + k));
    wr32(O(obj, 0x18), rom32(SPIT_DX + k));
    wr32(O(obj, 0x48), rom32(SPIT_GRAVITY + k));
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $03106A. Every fourth frame, the next colour. */
void SpitCycle(uint16_t obj)
{
    if (rd16(v_vblankCount) & 3) return;
    SpitColour(obj);
}

/* $031096. Hit (bit 6 or 7 of +$22), a spark off at a random angle, a health pickup one time
 * in 16 (by Random's low 4 bits), else gone. */
void SpitHit(uint16_t obj)
{
    if (!bit8(O(obj, 0x22), 6)) {
        if (!bit8(O(obj, 0x22), 7)) return;
        clr8(O(obj, 0x22), 7);
    } else {
        clr8(O(obj, 0x22), 6);
    }
    uint16_t angle = (uint16_t)(Random() & 0x1FE);
    SparkAtAngle(angle, rd16(O(obj, 0x10)), rd16(O(obj, 0x14)));
    if (!(Random() & 0xF)) {
        Random();
        DropHealthMaybeHere(obj, 0xF);
        return;
    }
    DONE(obj);
}

/* $031048. Falling by its gravity (+$48), the colours cycling, hits taken, gone from y $180. */
void SpitFall(uint16_t obj)
{
    SpitCycle(obj);
    SpitHit(obj);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + rd32(O(obj, 0x48)));
    if (rd16(O(obj, 0x14)) < 0x180) return;
    DONE(obj);
}

/* ---- the tentacles ---- */

/* $03133A. The sine table's y and x for an angle (d0), -> d0.w (x), d1.w (y). */
uint16_t SineXY(uint16_t angle, uint16_t *y)
{
    *y = rom16(SINE_Y + angle);
    return rom16(SINE_Y + (uint16_t)((angle + 0x80) & 0x1FE));
}

/* $031F8E. The link on the one before (+$44), at +$42 times the sines of +$40 from it, in
 * 16.16 (the sines' word by the distance). d2, the distance. */
void TentacleSwing(uint16_t obj)
{
    /* charged by instruction, paid before SineXY (the fit was 42 on entry, 184 on leaving) */
    uint16_t before = rd16(O(obj, 0x44)), sy;
    cpu_charge_insn(12 + 12 + 18);
    uint16_t sx = SineXY(rd16(O(obj, 0x40)), &sy);
    uint16_t d = rd16(O(obj, 0x42));
    cpu_charge_insn(12 + 2 * muls_cycles(d) + 18 + 16 + 18 + 16 + 16);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d;
    wr32(O(obj, 0x10), (uint32_t)((int32_t)(int16_t)sx * (int16_t)d) + rd32(O(before, 0x10)));
    wr32(O(obj, 0x14), (uint32_t)((int32_t)(int16_t)sy * (int16_t)d) + rd32(O(before, 0x14)));
}

/* $03146C. A spark (Spark88, sound $BB) off `obj` at a random angle, 8 times the sines a frame,
 * starting 4 frames on. */
void TentacleSpark(uint16_t obj, uint16_t slot)
{
    QueueSoundUnless2(0xBB);
    wr32(O(slot, 8), 0xE95DC);
    Spark88(slot);
    uint16_t angle = (uint16_t)(Random() & 0x1FE), sy;
    int32_t dx = (int32_t)(int16_t)SineXY(angle, &sy) << 3, dy = (int32_t)(int16_t)sy << 3;
    wr32(O(slot, 0x18), (uint32_t)dx);
    wr32(O(slot, 0x10), (uint32_t)(dx << 2) + rd32(O(obj, 0x10)));
    wr32(O(slot, 0x1C), (uint32_t)dy);
    wr32(O(slot, 0x14), (uint32_t)(dy << 2) + rd32(O(obj, 0x14)));
}

/* $03116E. Left of x $60, the eight objects chained from the anchor by +$44 gone. */
void TentacleRetire(uint16_t obj)
{
    if (rd16(O(obj, 0x10)) >= 0x60) return;
    uint16_t o = obj;
    for (int i = 0; i < 8; i++) {
        if (!rd16(O(o, 0x44))) continue;
        o = rd16(O(o, 0x44));
        DONE(o);
    }
}

/* $0310E6. Type $390, the anchor, TentacleRetire, then its state (the table at $310F6). */
void TentacleBase(uint16_t obj)
{
    TentacleRetire(obj);
    BossStateRel(obj, 0x0310F6);
}

/* $0310FC. Set up, unseen. */
void TentacleBaseInit(uint16_t obj)
{
    wr16(O(obj, 2), 0xD00);
    wr8(O(obj, 0x20), 0x50);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $03110E. Once left of x $180, eight links (type $394) at the anchor, each on the one before
 * (+$44), waiting 8k+1 frames, the last the head (type $398, the anchor in +$48). No slot for
 * one, the anchor gone. */
void TentacleBaseSpawn(uint16_t obj)
{
    if (rd16(O(obj, 0x10)) >= 0x180) return;
    wr16(O(obj, 0x44), obj);
    uint16_t slot = 0, type;
    for (int k = 7; k >= 0; k--) {
        if (!FreeOrSpareSlot(&slot, &type)) { DONE(obj); return; }
        uint16_t before = rd16(O(obj, 0x44));
        wr16(O(slot, 0x10), rd16(O(before, 0x10)));
        wr16(O(slot, 0x14), rd16(O(before, 0x14)));
        wr16(slot, 0x394);
        wr16(O(slot, 0x46), (uint16_t)(8 * k + 1));
        wr16(O(slot, 4), 0);
        wr16(O(slot, 0x44), before);
        wr16(O(obj, 0x44), slot);
    }
    wr16(slot, 0x398);
    wr16(O(slot, 0x48), obj);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $03116C. State 4, nothing. */
void TentacleBaseDone(uint16_t obj)
{
    (void)obj;
}

/* $031194. Type $394, a link, its state (the table at $311A0). */
void TentacleLink(uint16_t obj)
{
    BossStateRel(obj, 0x0311A0);
}

/* $0311AE. Set up. */
void TentacleLinkInit(uint16_t obj)
{
    wr16(O(obj, 2), 0xCD00);
    wr16(O(obj, 0xE), 0x1B9);
    wr32(O(obj, 8), 0xEB350);
    wr8(O(obj, 0x20), 0x60);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* loc_311EA, a spark off at a random angle of the lower half from the link's x at y $148 */
static void tentacle_splash(uint16_t obj)
{
    uint16_t angle = (uint16_t)((Random() & 0xFE) + 0x100);
    SparkAtAngle(angle, rd16(O(obj, 0x10)), 0x148);
}

/* $0311CE. State 2, on its link, after its frames, state 4 rising from angle $180 at distance
 * 0, a splash. */
void TentacleLinkWait(uint16_t obj)
{
    TentacleSwing(obj);
    wr16(O(obj, 0x46), (uint16_t)(rd16(O(obj, 0x46)) - 1));
    if (rd16(O(obj, 0x46))) return;
    wr16(O(obj, 0x40), 0x180);
    wr16(O(obj, 0x42), 0);
    wr16(O(obj, 4), 4);
    tentacle_splash(obj);
}

/* $031208. The head's state 2, TentacleLinkWait with sound $4D. */
void TentacleHeadWait(uint16_t obj)
{
    TentacleSwing(obj);
    wr16(O(obj, 0x46), (uint16_t)(rd16(O(obj, 0x46)) - 1));
    if (rd16(O(obj, 0x46))) return;
    wr16(O(obj, 0x40), 0x180);
    wr16(O(obj, 0x42), 0);
    QueueSoundUnless2(0x4D);
    wr16(O(obj, 4), 4);
    tentacle_splash(obj);
}

/* $03130E. Every fourth frame, a splash. */
void TentacleSplashes(uint16_t obj)
{
    if (rd16(v_vblankCount) & 3) return;
    tentacle_splash(obj);
}

/* $031232. State 4, the distance out by 8 to $40, splashing, then 3 sweeps (state 6). */
void TentacleLinkGrow(uint16_t obj)
{
    TentacleSwing(obj);
    TentacleSplashes(obj);
    wr16(O(obj, 0x42), (uint16_t)(rd16(O(obj, 0x42)) + 8));
    if (rd16(O(obj, 0x42)) != 0x40) return;
    wr16(O(obj, 0x46), 3);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $031254. State 6, the angle back by 2 to under $140, then state 8. */
void TentacleLinkSweep(uint16_t obj)
{
    TentacleSwing(obj);
    wr16(O(obj, 0x40), (uint16_t)(rd16(O(obj, 0x40)) - 2));
    if (rd16(O(obj, 0x40)) >= 0x140) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $03126C. At angle $19E, a cluster bomb of 3 towards the player. */
void TentacleThrow(uint16_t obj)
{
    if (rd16(O(obj, 0x40)) != 0x19E) return;
    uint16_t x = rd16(O(obj, 0x10)), y = rd16(O(obj, 0x14));
    if (rd16(PLAYER_OBJ + 0x10) >= rd16(O(obj, 0x10))) { SpawnCluster(obj, 2, 0, x, y); return; }
    SpawnCluster(obj, 2, 0x10, x, y);
}

/* $03129E. State 8, the angle on by 2 to $1A0, then another sweep (state 6), or after the
 * third, state $A. */
void TentacleLinkReturn(uint16_t obj)
{
    TentacleSwing(obj);
    wr16(O(obj, 0x40), (uint16_t)(rd16(O(obj, 0x40)) + 2));
    if (rd16(O(obj, 0x40)) < 0x1A0) return;
    wr16(O(obj, 0x46), (uint16_t)(rd16(O(obj, 0x46)) - 1));
    if (rd16(O(obj, 0x46))) { wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 2)); return; }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $03129A. The head's state 8, a throw at angle $19E, then TentacleLinkReturn. */
void TentacleHeadReturn(uint16_t obj)
{
    TentacleThrow(obj);
    TentacleLinkReturn(obj);
}

/* $0312C2. State $A, the distance in by 8 to -8, then $C0 frames on its link (state 2). */
void TentacleLinkShrink(uint16_t obj)
{
    TentacleSwing(obj);
    wr16(O(obj, 0x42), (uint16_t)(rd16(O(obj, 0x42)) - 8));
    if (rd16(O(obj, 0x42)) != 0xFFF8) return;
    wr16(O(obj, 0x46), 0xC0);
    wr16(O(obj, 4), 2);
}

/* $0312E2. The head's state $A, TentacleLinkShrink splashing, sound $4D at the end, then
 * state $C. */
void TentacleHeadShrink(uint16_t obj)
{
    TentacleSwing(obj);
    TentacleSplashes(obj);
    wr16(O(obj, 0x42), (uint16_t)(rd16(O(obj, 0x42)) - 8));
    if (rd16(O(obj, 0x42)) != 0xFFF8) return;
    QueueSoundUnless2(0x4D);
    wr16(O(obj, 0x46), 0xC0);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $03131C. The head's state $C, under water, splashing, $20 frames, then state 2 (the links
 * wait their $C0). */
void TentacleHeadUnder(uint16_t obj)
{
    TentacleSwing(obj);
    TentacleSplashes(obj);
    wr16(O(obj, 0x46), (uint16_t)(rd16(O(obj, 0x46)) - 1));
    if (rd16(O(obj, 0x46)) != 0xA0) return;
    wr16(O(obj, 4), 2);
}

/* $031446. State $C, a piece falling ($1000 a frame more), a spark every eighth frame, gone
 * from y $180. */
void TentaclePieceFall(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x1000);
    if (rd16(O(obj, 0x14)) >= 0x180) { DONE(obj); return; }
    if (rd16(v_vblankCount) & 7) return;
    uint16_t slot, type;
    if (!FreeSlot28Down(&slot, &type)) return;
    TentacleSpark(obj, slot);
}

/* $031352. Type $398, the head, dead (+$24 negative) in a state under $E, the seven links
 * from the anchor set falling (state $C) at 8 times the sines of a random angle of the lower
 * half, their +$21 0, and state $E, then its state (the table at $313B4). */
void TentacleHead(uint16_t obj)
{
    if (rd16(O(obj, 4)) < 0xE && (int16_t)rd16(O(obj, 0x24)) < 0) {
        uint16_t o = rd16(O(obj, 0x48));
        for (int i = 0; i < 8; i++) {
            o = rd16(O(o, 0x44));
            wr16(O(o, 4), 0xC);
            uint16_t angle = (uint16_t)((Random() & 0x7E) + 0x140), sy;
            uint16_t sx = SineXY(angle, &sy);
            wr32(O(o, 0x18), (uint32_t)((int32_t)(int16_t)sx << 3));
            wr32(O(o, 0x1C), (uint32_t)((int32_t)(int16_t)sy << 3));
            wr8(O(o, 0x21), 0);
        }
        wr16(O(obj, 4), 0xE);
        return;
    }
    BossStateRel(obj, 0x0313B4);
}

/* $0313C4. Set up, $64 hit points, the box $E818E818. */
void TentacleHeadInit(uint16_t obj)
{
    wr16(O(obj, 2), 0xCD00);
    wr16(O(obj, 0xE), 0x1B9);
    wr32(O(obj, 8), 0xEB338);
    wr8(O(obj, 0x20), 0x5C);
    wr16(O(obj, 0x24), 0x64);
    wr8(O(obj, 0x21), 0xC0);
    wr32(O(obj, 0x2C), 0xF010F010);
    wr32(O(obj, 0x28), 0xE818E818);
    wr8(O(obj, 0x22), 0);
    wr8(O(obj, 0x23), 5);
    wr16(O(obj, 0x26), 0x28);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $031410. The head's state $E, falling ($1800 a frame more), a spark at twice the speed every
 * fourth frame, gone from y $1A0. */
void TentacleHeadFall(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x1800);
    if (rd16(O(obj, 0x14)) >= 0x1A0) { DONE(obj); return; }
    if (rd16(v_vblankCount) & 3) return;
    uint16_t slot, type;
    if (!FreeSlot28Down(&slot, &type)) return;
    TentacleSpark(obj, slot);
    wr16(O(slot, 0x18), (uint16_t)(rd16(O(slot, 0x18)) << 1));
    wr16(O(slot, 0x1C), (uint16_t)(rd16(O(slot, 0x1C)) << 1));
}
