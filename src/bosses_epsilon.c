/* Epsilon 1, the opening's controller (type $484) and the shots it fires, the spread (type $27C)
 * and its trail, the barrage's emitter (type $2E8) and its rows (type $280). */
#include "game.h"

#define EPSILON        0xC620u      /* the boss's object (the first stage slot) */
#define RING           0xC7A0u      /* its ring's object */
#define EPSILON_BEAM   0x9420u      /* word, the beam the spread drags (0, none) */
#define SPREAD_STATES  0x047198u
#define EMITTER_STATES 0x0472D0u
#define ROW_STATES     0x047398u
#define OPEN_STATES    0x047B9Au
#define ROW_TILES      0x047408u    /* by the row's frame (+$5C), attribute words, */
#define ROW_BOXES      0x04741Au    /* the box's first word, */
#define ROW_BOXES2     0x04742Cu    /* and its second */

/* $0477D8. When the boss is hit (bit 0 of its +$4C) or beaten (bit 2), the shot becomes a
 * piece (mapping $E95DC, sub_2A79C). */
void EpsilonShotCheck(uint16_t obj)
{
    if (!bit8(EPSILON + 0x4C, 0) && !bit8(EPSILON + 0x4C, 2)) return;
    wr32(obj + 8, 0xE95DC);
    sub_2A79C(obj);
}

/* the shot hits the floor, a piece (mapping $E95DC, sub_2A79C) bouncing up at half its speed,
 * sideways by -4 to 3 */
static void shot_bounce(uint16_t obj)
{
    wr32(obj + 8, 0xE95DC);
    sub_2A79C(obj);
    wr32(obj + 0x18, 0);
    wr16(obj + 0x1C, (uint16_t)((int16_t)-rd16(obj + 0x1C) >> 1));
    wr16(obj + 0x18, (uint16_t)(rd16(obj + 0x18) + ((rd16(v_random) + obj) & 7) - 4));
}

/* $047146. Type $27C, a shot of the spread (+$5E set, a piece of its trail). Under y $150 it
 * bounces off the floor (the first one shakes plane A by 2 more, sound $E1), above y $20 or out
 * of x $70-$1D0 in the stage it goes (flags $1000). Either way the beam it drags goes. Else the
 * state's routine (the table at $47198, the trail's always state 4). */
void SpreadShot(uint16_t obj)
{
    EpsilonShotCheck(obj);
    wr16(obj + 0x5C, (uint16_t)(rd16(obj + 0x10) + rd16(v_camX)));
    if (rd16(obj + 0x14) >= 0x150) {
        wr8(obj + 0x21, 0);
        shot_bounce(obj);
        SpreadDropBeam();
        if (rd16(obj + 0x5E)) return;
        wr16(v_shakeLevelA, rd16(v_shakeLevelA) + 2);
        if (rd16(obj + 0x5E)) return;
        QueueSoundUnless2(0xE1);
        return;
    }
    if (rd16(obj + 0x14) <= 0x20 || rd16(obj + 0x5C) > 0x1D0 || rd16(obj + 0x5C) < 0x70) {
        wr16(obj + 2, 0x1000);
        SpreadDropBeam();
        return;
    }
    if (rd16(obj + 0x5E)) wr16(obj + 4, 4);
    BossStateRel(obj, SPREAD_STATES);
}

/* $04719E. State 0, +$48 frames. */
void SpreadWait(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $0471AA. State 2, a piece of the trail each frame (+$4A of them), moving as the shot, placed
 * the trail's offset (+$4C, +$50) away, which grows by +$54, +$58. */
void SpreadTrail(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot + 0x5E, 1);
    wr16(slot, 0x27C);
    wr16(slot + 0xE, 0x44F1);
    wr16(slot + 8, 0);
    wr16(slot + 0xA, 0xFCFC);
    wr16(slot + 2, 0x8CC0);
    wr32(slot + 0x2C, 0xFC04FC04);
    wr16(slot + 0x10, rd16(obj + 0x10));
    wr16(slot + 0x14, rd16(obj + 0x14));
    wr32(slot + 0x18, rd32(obj + 0x18));
    wr32(slot + 0x1C, rd32(obj + 0x1C));
    wr32(slot + 0x10, rd32(slot + 0x10) + rd32(obj + 0x4C));
    wr32(slot + 0x14, rd32(slot + 0x14) + rd32(obj + 0x50));
    wr32(obj + 0x4C, rd32(obj + 0x4C) + rd32(obj + 0x54));
    wr32(obj + 0x50, rd32(obj + 0x50) + rd32(obj + 0x58));
    wr16(obj + 0x4A, rd16(obj + 0x4A) - 1);
    if (rd16(obj + 0x4A)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $047220. State 4, the colours by the frame (none on every fourth). */
void SpreadBlink(uint16_t obj)
{
    switch (rd16(v_gameFrames) & 3) {
    case 0: return;
    case 1: wr16(obj + 0xE, 0x44F1); return;
    case 2: wr16(obj + 0xE, 0x44F6); return;
    default: wr16(obj + 0xE, 0x44F7); return;
    }
}

/* $0472AA. The beam the spread drags, freed. */
void SpreadDropBeam(void)
{
    if (!rd16(EPSILON_BEAM)) return;
    set8(rd16(EPSILON_BEAM) + 2, 4);
    wr16(EPSILON_BEAM, 0);
}

/* $0472C0. Type $2E8, the barrage's emitter, the state's routine (the table at $472D0). */
void BarrageEmitter(uint16_t obj)
{
    EpsilonShotCheck(obj);
    BossStateRel(obj, EMITTER_STATES);
}

/* $0472D8. State 0, $20 frames. */
void EmitterStart(uint16_t obj)
{
    wr16(obj + 0x48, 0x20);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $0472E4. State 2, the wait, then 8 frames more. */
void EmitterWait(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 0x48, 8);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $0472F6. State 4, blinking, then up to eight rows (type $280) at its x, y $60 up by $20, and
 * sound $AB. */
void EmitterFire(uint16_t obj)
{
    wr16(obj + 2, rd16(obj + 2) ^ 0x8000);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    uint16_t y = 0x60, n = 0;
    for (int k = 0; k < 8; k++) {
        uint16_t slot, type;
        if (!FreeSlot28(&slot, &type)) break;
        BarrageRowSet(slot);
        wr16(slot + 0x10, rd16(obj + 0x10));
        wr16(slot + 0x14, y);
        wr16(slot + 0x5E, n);
        n++;
        y -= 0x20;
    }
    wr16(obj + 0x48, 0x10);
    wr16(obj + 2, rd16(obj + 2) | 0x8000);
    wr16(obj + 4, rd16(obj + 4) + 2);
    QueueSoundUnless2(0xAB);
}

/* $04734A. A row (slot), type $280 falling at $C, its box, $14 frames. */
void BarrageRowSet(uint16_t slot)
{
    wr16(slot, 0x280);
    wr16(slot + 2, 0x8D80);
    wr16(slot + 0xE, 0x43D2);
    wr16(slot + 8, 0x300);
    wr16(slot + 0xA, 0xFCF0);
    wr16(slot + 0x1C, 0xC);
    wr16(slot + 0x48, 0x14);
}

/* $047374. State 6, $10 frames, then freed. */
void EmitterEnd(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    set8(obj + 2, 4);
}

/* $047382. Type $280, a row of the barrage. Below y $150 it bounces off the floor (the first
 * shakes plane A, sound $E1), else the state's routine (the table at $47398). */
void BarrageRow(uint16_t obj)
{
    if ((int16_t)rd16(obj + 0x14) > 0x150) {
        shot_bounce(obj);
        if (rd16(obj + 0x5E)) return;
        wr16(v_shakeLevelA, 2);
        QueueSoundUnless2(0xE1);
        return;
    }
    BossStateRel(obj, ROW_STATES);
}

/* $04739E. State 0, falling for +$48 frames, then it stops, harmful, for 4. */
void BarrageRowFall(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr32(obj + 0x1C, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x48, 4);
    wr8(obj + 0x21, 0x40);
    wr32(obj + 0x2C, 0xF808F010);
    wr16(obj + 0x26, 0xC8);
}

/* $0473C8. State 2, it opens and closes, a frame every 2 (+$5C up to $10, the tables), then it
 * falls at $10, harmless (state 4, nothing). */
void BarrageRowOpen(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 0x48, 2);
    wr16(obj + 0x5C, rd16(obj + 0x5C) + 2);
    if (rd16(obj + 0x5C) > 0x10) {
        wr8(obj + 0x21, 0);
        wr16(obj + 0x1C, 0x10);
        wr16(obj + 4, rd16(obj + 4) + 2);
        return;
    }
    uint16_t i = rd16(obj + 0x5C);
    wr16(obj + 0xE, rom16(ROW_TILES + i));
    wr16(obj + 8, rom16(ROW_BOXES + i));
    wr16(obj + 0xA, rom16(ROW_BOXES2 + i));
}

/* $047B8E. Type $484, the opening, the state's routine (the table at $47B9A). */
void EpsilonOpening(uint16_t obj)
{
    BossStateRel(obj, OPEN_STATES);
}

/* $047BA2. State 0, once v_stageTimer's high byte is 0, the ring (type $278) is put in its
 * slot, two rounds (+$4A). */
void OpeningStart(uint16_t obj)
{
    if (rd8(v_stageTimer)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x4A, 2);
    wr16(RING, 0x278);
    wr16(RING + 0xE, 0xC3C0);
    wr16(RING + 8, 0xA00);
    wr16(RING + 0xA, 0xF4F4);
    wr16(RING + 2, 0xC80);
}

/* $047BD4. State 2, when the ring is in its state 0, it is set going (+$5E 1, state 2). */
void OpeningGo(uint16_t obj)
{
    if (rd16(RING + 4)) return;
    wr16(RING + 0x5E, 1);
    wr16(RING + 4, rd16(RING + 4) + 2);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $047BEA. State 4, when the ring reaches its state $C it goes on (state $E), after the second
 * round $80 frames, else state 2 again. */
void OpeningRound(uint16_t obj)
{
    if (rd16(RING + 4) != 0xC) return;
    wr16(RING + 4, rd16(RING + 4) + 2);
    wr16(obj + 0x4A, rd16(obj + 0x4A) - 1);
    if (rd16(obj + 0x4A)) {
        wr16(obj + 4, rd16(obj + 4) - 2);
        return;
    }
    wr16(obj + 0x48, 0x80);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $047C0E. State 6, $80 frames, then it goes (flags $1000). */
void OpeningEnd(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 2, 0x1000);
}
