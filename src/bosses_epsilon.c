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
    Spark88Self(obj);
}

/* the shot hits the floor, a piece (mapping $E95DC, sub_2A79C) bouncing up at half its speed,
 * sideways by -4 to 3 */
static void shot_bounce(uint16_t obj)
{
    wr32(obj + 8, 0xE95DC);
    Spark88Self(obj);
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

/* ---- the ring's controller (type $278) ---- */

#define RING_STATES    0x046DACu    /* while it leads the boss's charges (+$5E clear) */
#define RING_STATES2   0x046F6Eu    /* in the opening (+$5E set) */
#define RING_COLUMNS   0x047050u    /* the columns the opening drops rows at, x from $120 */
#define EPSILON_NEAR   0x9474u      /* word, set when the player stayed near, the rounds stop */

/* $046D68. Type $278, the ring. When the boss is hit or beaten it hides, goes back to state 0
 * and the beam it dragged goes. Else the state's routine, the table at $46DAC, or at $46F6E in
 * the opening (+$5E). */
void EpsilonRing(uint16_t obj)
{
    if (bit8(EPSILON + 0x4C, 0) || bit8(EPSILON + 0x4C, 2)) {
        wr16(obj + 2, rd16(obj + 2) & 0x7FFF);
        wr16(obj + 4, 0);
        if (rd16(EPSILON_BEAM)) {
            set8(rd16(EPSILON_BEAM) + 2, 4);
            wr16(EPSILON_BEAM, 0);
            return;
        }
    }
    if (rd16(obj + 0x5E)) {
        BossStateRel(obj, RING_STATES2);
        return;
    }
    BossStateRel(obj, RING_STATES);
}

/* $046DBC. State 2, shown at the boss's place, four rounds, its heading unset, $40 frames. */
void RingStart(uint16_t obj)
{
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 2, rd16(obj + 2) | 0x8000);
    wr16(obj + 0x10, rd16(EPSILON + 0x10));
    wr16(obj + 0x14, rd16(EPSILON + 0x14));
    wr16(obj + 0x4A, 4);
    wr16(obj + 0x4E, 0xFFFF);
    wr16(obj + 0x48, 0x40);
}

/* $046DE6. State 4, after the player, until it is within $10 by $18 of the player or +$48 runs
 * out, then (once no beam is out) it stops for $10 frames. */
void RingChase(uint16_t obj)
{
    RingTurn(obj);
    uint16_t dx = (uint16_t)(rd16(v_playerX) - rd16(obj + 0x10));
    if ((int16_t)dx < 0) dx = (uint16_t)-dx;
    int near = 0;
    if (dx < 0x10) {
        uint16_t dy = (uint16_t)(rd16(v_playerY) - rd16(obj + 0x14));
        if ((int16_t)dy < 0) dy = (uint16_t)-dy;
        near = dy < 0x18;
    }
    if (!near) {
        wr16(obj + 0x48, rd16(obj + 0x48) - 1);
        if ((int16_t)rd16(obj + 0x48) >= 0) return;
    }
    if (rd16(EPSILON_BEAM)) return;
    wr16(obj + 0x48, 0x10);
    wr32(obj + 0x18, 0);
    wr32(obj + 0x1C, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046E30. Every 4 frames the heading (+$4E, first set straight at the player) turns $10 toward
 * the player (+$4C), the speed 16 times the sines along it. */
void RingTurn(uint16_t obj)
{
    if (!(rd16(v_gameFrames) & 3)) {
        uint32_t d1 = 0, a0;
        uint16_t to = AngleToPlayer(obj, &d1, &a0);
        if ((int16_t)rd16(obj + 0x4E) < 0) {
            wr16(obj + 0x4E, to);
        } else {
            uint16_t off = (uint16_t)((rd16(obj + 0x4E) - to) & 0x1FF);
            if (off) wr16(obj + 0x4C, off >= 0x100 ? 0x10 : 0xFFF0);
        }
    }
    wr16(obj + 0x4E, (uint16_t)(rd16(obj + 0x4E) + rd16(obj + 0x4C)));
    wr16(obj + 0x4E, rd16(obj + 0x4E) & 0x1FF);
    uint16_t a = rd16(obj + 0x4E) & 0x1FE;
    int32_t vy = (int16_t)rom16(BOSS_SINES - 0x80 + a);
    int32_t vx = (int16_t)rom16(BOSS_SINES + a);
    wr32(obj + 0x18, (uint32_t)vx << 4);
    wr32(obj + 0x1C, (uint32_t)vy << 4);
}

/* $046EA2. State 6, blinking, then the beam (type $10) at it, and state 8. Another round
 * (shown, its turn reset) unless the player stayed near or it was the last, $10 frames (8 on
 * the harder settings). */
void RingBeam(uint16_t obj)
{
    wr16(obj + 2, rd16(obj + 2) ^ 0x8000);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) >= 0) return;
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(EPSILON_BEAM, slot);
    wr16(slot, 0x10);
    wr16(slot + 0xE, 0xC3C9);
    wr16(slot + 8, 0xA00);
    wr16(slot + 0xA, 0xF4F4);
    wr16(slot + 2, 0x8080);
    wr16(slot + 0x10, rd16(obj + 0x10));
    wr16(slot + 0x14, rd16(obj + 0x14));
    wr16(obj + 4, rd16(obj + 4) + 2);
    int again = 0;
    if (!rd16(EPSILON_NEAR)) {
        wr16(obj + 0x4A, rd16(obj + 0x4A) - 1);
        again = rd16(obj + 0x4A) != 0;
    }
    if (again) {
        wr16(obj + 0x4C, 0);
        wr16(obj + 2, rd16(obj + 2) | 0x8000);
    } else {
        wr16(obj + 2, rd16(obj + 2) & 0x7FFF);
    }
    wr16(obj + 0x48, rd16(v_difficulty) ? 8 : 0x10);
}

/* $046F1E. State 8, after the player for +$48 frames, then it stops. */
void RingFollow(uint16_t obj)
{
    RingTurn(obj);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) >= 0) return;
    wr32(obj + 0x18, 0);
    wr32(obj + 0x1C, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046F3A. State $C, another round from state 4 ($40 frames), or hidden back in state 0. */
void RingRound(uint16_t obj)
{
    if (!rd16(EPSILON_NEAR) && rd16(obj + 0x4A)) {
        wr16(obj + 0x48, 0x40);
        wr16(obj + 4, 4);
        return;
    }
    clr8(obj + 2, 7);
    wr16(obj + 4, 0);
}

/* $046F80. The opening's state 2, eight rounds, the columns 0-7 in order at +$50 (bytes), then
 * shuffled. */
void RingDealStart(uint16_t obj)
{
    wr16(obj + 0x4A, 8);
    wr16(obj + 0x48, 8);
    wr16(obj + 4, rd16(obj + 4) + 2);
    for (int k = 0; k < 8; k++) wr8(obj + 0x50 + k, (uint8_t)k);
    RingShuffle(obj);
}

/* $046FA2. State 4, two of the columns swapped by the random number (none when it picks one
 * twice) for 8 frames that swap, then a random shift of 0-$1F (+$4E). */
void RingShuffle(uint16_t obj)
{
    uint16_t i = rd8(v_random) & 7, j = rd8(v_random + 1) & 7;
    if (i == j) return;
    uint8_t b = rd8(obj + 0x50 + i);
    reg_d2 = (reg_d2 & 0xFFFFFF00u) | b;
    wr8(obj + 0x50 + i, rd8(obj + 0x50 + j));
    wr8(obj + 0x50 + j, b);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 0x4E, rd16(v_random) & 0x1F);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $046FE0. State 6, a slot kept for the emitter (type $10, +$4C), $20 frames ($28 on the
 * easiest), then RingDrop. */
void RingTake(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot, 0x10);
    wr16(obj + 0x4C, slot);
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x48, rd16(v_difficulty) ? 0x20 : 0x28);
    RingDrop(obj);
}

/* $04700A. State 8, then shown above the next column (+$4A's), x $120 on in the stage plus the
 * shift, at the player's y, 8 frames. */
void RingDrop(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 2, rd16(obj + 2) | 0x8000);
    wr16(obj + 0x48, 8);
    wr16(obj + 4, rd16(obj + 4) + 2);
    uint16_t col = rd8(obj + 0x50 + (uint16_t)(rd16(obj + 0x4A) - 1)) & 0xF;
    uint16_t x = (uint16_t)(rom16(RING_COLUMNS + col * 2) + 0x120 - rd16(v_camX) + rd16(obj + 0x4E));
    wr16(obj + 0x10, x);
    wr16(obj + 0x14, rd16(v_playerY));
}

/* $047068. State $A, then hidden, the kept slot becomes the barrage's emitter (type $2E8) at it,
 * the next round from state 6, or state $C after the last (or when the player stayed near). */
void RingEmit(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    wr16(obj + 2, rd16(obj + 2) & 0x7FFF);
    uint16_t e = rd16(obj + 0x4C);
    wr16(e, 0x2E8);
    wr16(e + 0xE, 0xC3C9);
    wr16(e + 8, 0xA00);
    wr16(e + 0xA, 0xF4F4);
    wr16(e + 2, 0x8080);
    wr16(e + 0x10, rd16(obj + 0x10));
    wr16(e + 0x14, rd16(obj + 0x14));
    if (!rd16(EPSILON_NEAR)) {
        wr16(obj + 0x4A, rd16(obj + 0x4A) - 1);
        if (rd16(obj + 0x4A)) {
            wr16(obj + 4, 6);
            return;
        }
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $0470BC. State $E, back to state 0. */
void RingReset(uint16_t obj)
{
    wr16(obj + 4, 0);
}

/* loc_470D4, obj made a shot of the spread (type $27C) of +$4A pieces, sent along its angle
 * (+$58) at 64 times the sines, the trail's offsets the other way */
static void spread_set(uint16_t obj)
{
    wr16(obj, 0x27C);
    wr16(obj + 0xE, 0x44F1);
    wr16(obj + 8, 0);
    wr16(obj + 0xA, 0xFCFC);
    wr16(obj + 2, 0x8C80);
    wr16(obj + 0x26, 0xC8);
    wr8(obj + 0x21, 0x40);
    wr32(obj + 0x2C, 0xFC04FC04);
    wr16(obj + 0x48, 2);
    uint16_t a = rd16(obj + 0x58) & 0x1FE;
    int32_t vy = (int16_t)rom16(BOSS_SINES - 0x80 + a);
    int32_t vx = (int16_t)rom16(BOSS_SINES + a);
    uint32_t x = (uint32_t)vx << 6, y = (uint32_t)vy << 6;
    wr32(obj + 0x18, x);
    wr32(obj + 0x1C, y);
    x = (uint32_t)-x;
    y = (uint32_t)-y;
    wr32(obj + 0x4C, x);
    wr32(obj + 0x50, y);
    wr32(obj + 0x54, x);
    wr32(obj + 0x58, y);
}

/* $0470C2. The object a spread shot of 5 pieces. */
void SpreadSet5(uint16_t obj)
{
    wr16(obj + 0x4A, 5);
    spread_set(obj);
}

/* $0470CC. Of $B pieces. */
void SpreadSet11(uint16_t obj)
{
    wr16(obj + 0x4A, 0xB);
    spread_set(obj);
}

/* ---- the rings' pillars (type $284) ---- */

#define PILLAR_STATES  0x0474F2u
#define PILLAR_ANGLES  0x9400u      /* words, six angles the pillars rise at */
#define PILLAR_HEIGHTS 0x942Cu      /* words, each pillar's height (by +$4A) */
#define PILLAR_PHASES  0x944Eu      /* words, each pillar's phase (by +$4A) */
#define PILLAR_ROWS    0x9466u      /* words, six row offsets */

/* $047486. Type $284, one of the pillars (+$4A its number, +$4E the cap on it). When the boss
 * is hit it goes to state $C (if before it), beaten to state 0, either way it hides and its cap
 * falls off as a piece. Then the state's routine (the table at $474F2). */
void EpsilonPillar(uint16_t obj)
{
    if (bit8(EPSILON + 0x4C, 0)) {
        if (rd16(obj + 4) >= 0xC) goto run;
        wr16(obj + 4, 0xC);
    } else if (bit8(EPSILON + 0x4C, 2)) {
        wr16(obj + 4, 0);
    } else {
        goto run;
    }
    wr16(obj + 2, rd16(obj + 2) & 0x7FFF);
    uint16_t cap = rd16(obj + 0x4E);
    if (cap) {
        Spark88(cap);
        wr32(cap + 8, 0xE953C);
        wr16(cap + 0x10, rd16(obj + 0x10));
        wr16(cap + 0x14, rd16(obj + 0x14));
        uint16_t shown = rd16(obj + 2) & 0x8000;
        wr16(cap + 2, rd16(cap + 2) & 0x7FFF);
        wr16(cap + 2, rd16(cap + 2) | shown);
    }
run:
    BossStateRel(obj, PILLAR_STATES);
}

/* its angle among the six (+$4A, less 6 from the seventh on) */
static uint16_t pillar_angle(uint16_t obj)
{
    uint16_t i = rd16(obj + 0x4A);
    if (i >= 6) i -= 6;
    return rd16(PILLAR_ANGLES + i * 2);
}

/* $047508. State 2, once its angle reaches $80, phase $80. */
void PillarWait(uint16_t obj)
{
    if (pillar_angle(obj) < 0x80) return;
    PillarPhase(obj, 0x80);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $047532. State 4, once its angle is in $120-$17F, placed, with two sparks (sub_2A7BE, mapping
 * $E95C0) 8 to either side, 2 frames. */
void PillarRise(uint16_t obj)
{
    uint16_t a = pillar_angle(obj);
    if (a < 0x120 || a >= 0x180) return;
    wr16(obj + 0x48, 2);
    wr16(obj + 4, rd16(obj + 4) + 2);
    PillarPlace(obj);
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    Spark160(slot);
    wr32(slot + 8, 0xE95C0);
    wr16(slot + 0xE, 0x480);
    wr16(slot + 0x10, rd16(obj + 0x10));
    wr16(slot + 0x10, rd16(slot + 0x10) + 8);
    wr16(slot + 0x14, rd16(obj + 0x14));
    if (!FreeSlot28(&slot, &type)) return;
    Spark160(slot);
    wr32(slot + 8, 0xE95C0);
    wr16(slot + 0xE, 0x480);
    wr16(slot + 0x10, rd16(obj + 0x10));
    wr16(slot + 0x10, rd16(slot + 0x10) + 0xFFF8);
    wr16(slot + 0x14, rd16(obj + 0x14));
}

/* $0475C4. Its place, x the ring's ($C690) plus its own offset (+$4C), y $1C0 less its height.
 * (The 68k also reads its height into d0 first and drops it.) */
void PillarPlace(uint16_t obj)
{
    wr16(obj + 0x10, (uint16_t)(rd16(0xC690) + rd16(obj + 0x4C)));
    uint16_t h = rd16(PILLAR_HEIGHTS + rd16(obj + 0x4A) * 2);
    wr16(obj + 0x14, (uint16_t)(0x1E0 - h - 0x20));
}

/* $0475FA. State 6, then shown, harmful, rising at 9, its cap shown on it, $80 frames, sound
 * $50. */
void PillarShow(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if (rd16(obj + 0x48)) return;
    PillarPlace(obj);
    wr16(obj + 0x1C, 9);
    wr16(obj + 2, rd16(obj + 2) | 0x8000);
    wr8(obj + 0x21, 0x40);
    wr16(obj + 0x50, 0);
    uint16_t cap = rd16(obj + 0x4E);
    wr16(cap + 2, rd16(cap + 2) | 0x8000);
    wr16(cap + 0x10, rd16(obj + 0x10));
    wr16(cap + 0x14, rd16(obj + 0x14));
    wr16(obj + 0x48, 0x80);
    wr16(obj + 4, rd16(obj + 4) + 2);
    QueueSoundUnless2(0x50);
}

/* $04765A. Its phase 0. */
void PillarPhaseClear(uint16_t obj)
{
    PillarPhase(obj, 0);
}

/* $04765C. Its phase (PILLAR_PHASES by +$4A). */
void PillarPhase(uint16_t obj, uint16_t phase)
{
    wr16(PILLAR_PHASES + rd16(obj + 0x4A) * 2, phase);
}

/* $04766C. State 8, its phase up $10 a frame to $120, its cap up 4 a frame to $20 above it, at
 * y $150 it hides, harmless, the cap falls off as a piece (bouncing at a quarter of its
 * speed) and it stops. */
void PillarUp(uint16_t obj)
{
    if (rd16(obj + 0x48) != 0x120) {
        PillarPhase(obj, rd16(obj + 0x48));
        wr16(obj + 0x48, rd16(obj + 0x48) + 0x10);
    }
    if (rd16(obj + 0x50) != 0x20) wr16(obj + 0x50, rd16(obj + 0x50) + 4);
    uint16_t cap = rd16(obj + 0x4E);
    wr16(cap + 2, rd16(cap + 2) | 0x8000);
    wr16(cap + 0x10, rd16(obj + 0x10));
    wr16(cap + 0x14, rd16(obj + 0x14));
    wr16(cap + 0x14, (uint16_t)(rd16(cap + 0x14) - rd16(obj + 0x50)));
    if (rd16(obj + 0x14) < 0x150) return;
    wr16(obj + 2, rd16(obj + 2) & 0x7FFF);
    wr8(obj + 0x21, 0);
    cap = rd16(obj + 0x4E);
    Spark88(cap);
    wr16(cap + 0x10, rd16(obj + 0x10));
    wr16(cap + 0x14, rd16(obj + 0x14));
    wr32(cap + 8, 0xE953C);
    wr16(cap + 0x1C, (uint16_t)((int16_t)-rd16(obj + 0x1C) >> 2));
    wr32(obj + 0x1C, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
}

/* $0476F4. State $A, phase 0, back to state 0. */
void PillarEnd(uint16_t obj)
{
    PillarPhaseClear(obj);
    wr16(obj + 4, 0);
}

/* $047700. State $E, sinking (PillarSink) until y $140, a piece of rubble every 4 frames. */
void PillarFall(uint16_t obj)
{
    PillarSink(obj);
    if ((int16_t)rd16(obj + 0x14) >= 0x140) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        return;
    }
    if (rd16(v_gameFrames) & 3) return;
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    Spark88(slot);
    wr16(slot + 0x10, rd16(obj + 0x10));
    wr16(slot + 0x14, rd16(obj + 0x14));
    wr16(slot + 0x1C, 0xFFFE);
    wr16(slot + 0x18, (uint16_t)(((rd16(v_random) + obj) & 3) - 2));
    wr32(slot + 8, 0xE95DC);
}

/* $047754. Its phase up $20 (+$50), placed, its row's offset 2 lower. */
void PillarSink(uint16_t obj)
{
    wr16(obj + 0x50, rd16(obj + 0x50) + 0x20);
    PillarPhase(obj, rd16(obj + 0x50));
    wr16(obj + 0x10, (uint16_t)(rd16(0xC690) + rd16(obj + 0x4C)));
    uint16_t i = (uint16_t)(rd16(obj + 0x4A) * 2);
    wr16(obj + 0x14, (uint16_t)(0x1E0 - rd16(PILLAR_HEIGHTS + i) - 0x20));
    if (i >= 0xC) i -= 0xC;
    wr16(PILLAR_ROWS + i, rd16(PILLAR_ROWS + i) + 0xFFFE);
}

/* $04779E. State $10, blown up (sub_2BEBC), its row's offset $FF00, it falls as a piece. */
void PillarBlast(uint16_t obj)
{
    SpawnExplosionUp(obj);
    wr16(PILLAR_ROWS + rd16(obj + 0x4A) * 2, 0xFF00);
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr32(obj + 8, 0xE953C);
    wr16(obj + 0x1C, 0xFFFF);
    Spark88Self(obj);
}

/* $0477CE. State $12, gone (type 0, bit 4 of +2 cleared). */
void PillarGone(uint16_t obj)
{
    wr16(obj, 0);
    clr8(obj + 2, 4);
}
