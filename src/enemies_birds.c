/* The birds (type $90), they fly in from a side, land, hop toward the player or hover over it
 * dropping things (type $2BC), and fall when shot (type $1DC). Alien Soldier's instructions,
 * routine by routine. */
#include "game.h"

#define BIRD_TILES 0x8274u     /* word, the birds' tile word (v_artTiles + 6) */

uint32_t reg_d2;

/* lea table(pc,d0.w),a0, adda.w (a0),a0, jmp (a0) */
static void jump_rel(uint32_t table, uint16_t index, uint16_t obj)
{
    uint32_t at = table + (uint32_t)(int32_t)(int16_t)index;
    call_object(at + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}

/* $02DA3A. A bird's look and boxes, +$27, +$25 and +$5A (times 16) from the table at $2DA88 by
 * `kind`. */
void BirdInit(uint16_t obj, uint16_t kind)
{
    wr16(O(obj, 2), 0x6F00);
    wr16(O(obj, 0xE), (uint16_t)(rd16(BIRD_TILES) | rd16(v_shotPriority)));
    wr8(O(obj, 0x20), 0x48);
    wr8(O(obj, 0x21), 0xC0);
    wr32(O(obj, 0x2C), 0xFC04FC04);
    wr32(O(obj, 0x28), 0xF010F010);
    uint32_t t = 0x02DA88u + (uint32_t)(int32_t)(int16_t)kind;
    wr8(O(obj, 0x27), rom8(t));
    wr8(O(obj, 0x25), rom8(t + 1));
    wr16(O(obj, 0x5A), (uint16_t)(rom8(t + 2) << 4));
}

/* $02DA8C. The pose +$5C's art (the table at $2DAA0). */
void BirdArt(uint16_t obj)
{
    /* charged by instruction (the 68000's times), move.w, beq.s, subq.w, move.l, clr.w, rts */
    uint16_t pose = rd16(O(obj, 0x5C));
    if (!pose) { cpu_charge_insn(12 + 10 + 16); return; }
    wr32(O(obj, 8), rom32(0x02DAA0u + (uint32_t)(int32_t)(int16_t)(uint16_t)(pose - 4)));
    wr16(O(obj, 0xC), 0);
    cpu_charge_insn(12 + 8 + 4 + 30 + 16 + 16);
}

/* $02DAB0. Facing the way it moves (flipped going left), still, as it was. */
void BirdFace(uint16_t obj)
{
    /* charged by instruction (the 68000's times), tst.l, beq.s, btst, bne.s, andi.w or ori.w,
     * rts */
    if (!rd32(O(obj, 0x18))) { cpu_charge_insn(16 + 10 + 16); return; }
    if (!bit8(O(obj, 0x18), 7)) {
        wr16(O(obj, 0xE), rd16(O(obj, 0xE)) & 0xF7FF);
        cpu_charge_insn(16 + 8 + 16 + 8 + 20 + 16);
        return;
    }
    wr16(O(obj, 0xE), rd16(O(obj, 0xE)) | 0x800);
    cpu_charge_insn(16 + 8 + 16 + 10 + 20 + 16);
}

/* loc_2DEC8. Shot down, type $1DC, bounced back and up, harmless, 4 puffs to go. */
static void bird_hit(uint16_t obj)
{
    /* clr.w, move.w, move.l, neg.l, move.l, move.l, clr.w, clr.b twice, move.w twice, bra.w */
    cpu_charge_insn(16 + 12 + 16 + 6 + 16 + 24 + 16 + 16 + 16 + 16 + 16 + 10);
    wr16(O(obj, 4), 0);
    wr16(obj, 0x1DC);
    wr32(O(obj, 0x18), 0 - rd32(O(obj, 0x18)));
    wr32(O(obj, 0x1C), 0xFFFD8000);
    wr16(O(obj, 0x24), 0);
    wr8(O(obj, 0x21), 0);
    wr8(O(obj, 0x23), 0);
    wr16(O(obj, 0x4A), 4);
    wr16(O(obj, 0x5C), 8);
    BirdArt(obj);
}

/* $02DACE. Type $90. After its first frame, shot to nothing or the spawns stopped, it falls,
 * touched by the player (not a spent shot), a puff (sound $BC, sub_2A79C). Then its state (the
 * table at $2DB3E), its art, its facing. */
void Bird(uint16_t obj)
{
    /* charged by instruction (the 68000's times), tst.w, beq.s, tst.w, bmi.w, tst.w, bpl.w,
     * bclr, beq.s, btst, bne.w, move.b, jsr, clr.l twice, move.l, clr.w, jmp, jsr, clr.w, bsr.s,
     * then bsr.w and bra.w */
    uint32_t c = 12;
    if (rd16(O(obj, 4))) {
        c += 8 + 12;
        if ((int16_t)rd16(O(obj, 0x24)) < 0) { cpu_charge_insn(c + 10); bird_hit(obj); return; }
        c += 12 + 12;
        if ((int16_t)rd16(v_spawnDelay) >= 0) { cpu_charge_insn(c + 10); bird_hit(obj); return; }
        c += 12 + 20;
        int touched = bit8(O(obj, 0x22), 7);
        clr8(O(obj, 0x22), 7);
        if (touched) {
            c += 8 + 16;
            if (bit8(O(obj, 0x22), 4)) { cpu_charge_insn(c + 10); bird_hit(obj); return; }
            cpu_charge_insn(c + 12 + 4 + 20);
            QueueSoundUnless2(0xBC);
            wr32(O(obj, 0x18), 0);
            wr32(O(obj, 0x1C), 0);
            wr32(O(obj, 8), 0xE953C);
            wr16(O(obj, 0xC), 0);
            cpu_charge_insn(24 + 24 + 24 + 16 + 12);
            Spark88Self(obj);
            return;
        }
        cpu_charge_insn(c + 10 + 20);
        Random();
        wr16(O(obj, 6), 0);
        c = 16;
    } else c += 10;
    cpu_charge_insn(c + 18);
    BirdState(obj);
    cpu_charge_insn(18);
    BirdArt(obj);
    cpu_charge_insn(10);
    BirdFace(obj);
}

/* $02DB2E. No new pose, the state (the table at $2DB3E). */
void BirdState(uint16_t obj)
{
    wr16(O(obj, 0x5C), 0);
    jump_rel(0x02DB3Eu, rd16(O(obj, 4)), obj);
}

/* $02DB5C. Set up at x $1E0 facing left, or (+$5F bit 0) $70 facing right, flying in (state 2,
 * the second bird of a pair, $25 2), or with +$5F bit 1 hopping in (state 6). */
void BirdStart(uint16_t obj)
{
    BirdInit(obj, 0);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    if (!bit8(O(obj, 0x5F), 0)) {
        wr16(O(obj, 0x10), 0x1E0);
        wr16(O(obj, 0xE), rd16(O(obj, 0xE)) | 0x800);
    } else {
        wr16(O(obj, 0x10), 0x70);
        wr16(O(obj, 0xE), rd16(O(obj, 0xE)) & 0xF7FF);
    }
    if (bit8(O(obj, 0x5F), 1)) {
        wr16(O(obj, 4), 6);
        return;
    }
    wr16(O(obj, 4), 2);
    if (rd16(0xDB20) == 0x1B8) wr8(O(obj, 0x25), 2);
}

/* $02DBAE. State 2, flying across, $20000 a frame, in front. */
void BirdFlyIn(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x5C), 4);
    wr16(O(obj, 2), rd16(O(obj, 2)) | 0x8000);
    if (!bit8(O(obj, 0x5F), 0)) {
        wr32(O(obj, 0x18), 0xFFFE0000);
        return;
    }
    wr32(O(obj, 0x18), 0x20000);
}

/* $02DBDA. State 4, flying, dropping. */
void BirdFlyAcross(uint16_t obj)
{
    BirdDrop(obj);
}

/* $02DBE0. State 6, hopping in (pose 8, 4 hops). */
void BirdHopIn(uint16_t obj)
{
    wr16(O(obj, 2), rd16(O(obj, 2)) | 0x8000);
    wr16(O(obj, 0x5C), 8);
    wr16(O(obj, 0x4A), 4);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02DC04. State 8, in the air (+$58 a wall's bits), landed, still (pose $C, 4 frames, state
 * $A), falling, $4000 a frame, past $58000 to state $10. */
void BirdHop(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 20 on entry, 150 on leaving,
     * addi.l #,d16 32, cmpi.l #,d16 24, clr.l d16 24) */
    cpu_charge_insn(20);
    TerrainSides(obj);
    wr8(O(obj, 0x58), rd8(O(obj, 7)));
    uint32_t c = 20 + 16;
    if (!bit8(O(obj, 0x1C), 7)) {
        cpu_charge_insn(c + 8 + 20);
        TerrainDown(obj);
        c = 16;
        if (bit8(O(obj, 6), 0)) {
            wr32(O(obj, 0x18), 0);
            wr16(O(obj, 0x5C), 0xC);
            wr16(O(obj, 0x48), 4);
            wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
            cpu_charge_insn(c + 10 + 24 + 16 + 16 + 16 + 16);
            return;
        }
        c += 8;
    } else c += 10;
    cpu_charge_insn(c + 20);
    TerrainUpRising(obj);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4000);
    if ((int32_t)rd32(O(obj, 0x1C)) <= 0x58000) { cpu_charge_insn(32 + 24 + 8 + 16); return; }
    wr16(O(obj, 0x5C), 8);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 8));
    cpu_charge_insn(32 + 24 + 10 + 16 + 16 + 16);
}

/* $02DC62. State $A, landed, the next hop (state $C), or after the last a rest of $41 frames
 * (state $E). */
void BirdLanded(uint16_t obj)
{
    wr16(O(obj, 0x5C), 0xC);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (!rd16(O(obj, 0x4A))) {
        wr16(O(obj, 0x5C), 0xC);
        wr16(O(obj, 0x48), 0x40);
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 4));
        return;
    }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02DC8C. State $C, a hop toward the player ($20000 a frame), within $80, a high one that
 * leaves the ground (state $12), else back to state 8, higher against a wall. */
void BirdHopToPlayer(uint16_t obj)
{
    uint16_t dx, dy;
    uint32_t one;
    uint16_t d = PlayerDistance(obj, &dx, &dy, &one);
    if ((int16_t)dx < 0) wr32(O(obj, 0x18), 0xFFFE0000);
    else wr32(O(obj, 0x18), 0x20000);
    if (d < 0x80) {
        wr16(O(obj, 0x5C), 8);
        wr32(O(obj, 0x1C), 0xFFFA8000);
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 6));
        return;
    }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 4));
    if (rd8(O(obj, 0x58))) {
        wr16(O(obj, 0x5C), 8);
        wr32(O(obj, 0x1C), 0xFFFB0000);
        return;
    }
    wr16(O(obj, 0x5C), 0x10);
    wr32(O(obj, 0x1C), 0xFFFD8000);
}

/* $02DCEC. State $E, the rest, then 4 more hops. */
void BirdRest(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 0x4A), 4);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 2));
}

/* $02DCFE. State $10 (no record reaches it), rising $4000 a frame faster, to $58000. */
void BirdRise(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0xFFFFC000);
    if ((int32_t)rd32(O(obj, 0x1C)) > (int32_t)0xFFFA8000) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02DD16. State $12, slowing $4000 a frame, to $28000 down. */
void BirdTakeOff(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4000);
    if ((int32_t)rd32(O(obj, 0x1C)) < 0x28000) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02DD2E. State $14, up again, to $20000, then hovering $100 frames (pose 4). */
void BirdClimb(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0xFFFFC000);
    if ((int32_t)rd32(O(obj, 0x1C)) > (int32_t)0xFFFE0000) return;
    wr16(O(obj, 0x48), 0x100);
    wr16(O(obj, 0x5C), 4);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02DD52. State $16, hovering over the player, dropping, then leaving (pose 4). */
void BirdHover(uint16_t obj)
{
    BirdFollow(obj);
    BirdDrop(obj);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 0x5C), 4);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02DD6C. State $18, falling $4000 a frame faster, to $20000. */
void BirdDip(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4000);
    if ((int32_t)rd32(O(obj, 0x1C)) < 0x20000) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02DD84. State $1A, leaving, up $2000 a frame more (while going down), faster across $800. */
void BirdLeave(uint16_t obj)
{
    if (!bit8(O(obj, 0x1C), 7)) wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0xFFFFE000);
    if (!bit8(O(obj, 0x18), 7)) {
        wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + 0x800);
        return;
    }
    wr32(O(obj, 0x18), rd32(O(obj, 0x18)) + 0xFFFFF800);
}

/* the speed at `off` toward a target `d` away, by `step`, within -$20000..$20000 */
static void speed_toward(uint16_t obj, uint16_t off, int16_t d, uint32_t step)
{
    if (!d) return;
    if (d < 0) {
        wr32(O(obj, off), rd32(O(obj, off)) - step);
        if ((int32_t)rd32(O(obj, off)) < (int32_t)0xFFFE0000) wr32(O(obj, off), 0xFFFE0000);
        return;
    }
    wr32(O(obj, off), rd32(O(obj, off)) + step);
    if ((int32_t)rd32(O(obj, off)) > 0x20000) wr32(O(obj, off), 0x20000);
}

/* $02DDB0. Toward a place $60 over the player, every $20 frames a new random offset (+$4C up
 * to $40 either way across, +$4E $20 up or down), $2000 a frame across, $4000 up and down. */
void BirdFollow(uint16_t obj)
{
    if (!(rd16(v_gameFrames) & 0x1F)) {
        wr16(O(obj, 0x4C), (uint16_t)((rd8(v_random) & 0x7F) - 0x40));
        wr16(O(obj, 0x4E), (uint16_t)((rd8(v_random + 1) & 0x3F) - 0x20));
    }
    uint16_t dx = (uint16_t)(rd16(v_playerX) + rd16(O(obj, 0x4C)));
    uint16_t dy = (uint16_t)(rd16(v_playerY) - 0x60 + rd16(O(obj, 0x4E)));
    dx = (uint16_t)(dx - rd16(O(obj, 0x10)));
    speed_toward(obj, 0x18, (int16_t)dx, 0x2000);
    dy = (uint16_t)(dy - rd16(O(obj, 0x14)));
    speed_toward(obj, 0x1C, (int16_t)dy, 0x4000);
}

/* $02DE70. Every $20 frames a dropping (type $2BC) from under it, moving the way it flies (the
 * slot FreeSlot28 gives is taken, free or not). */
void BirdDrop(uint16_t obj)
{
    if (rd16(v_gameFrames) & 0x1F) return;
    uint16_t slot, type;
    FreeSlot28(&slot, &type);
    wr16(slot, 0x2BC);
    wr8(O(slot, 0x20), rd8(O(obj, 0x20)));
    wr8(O(slot, 0x20), (uint8_t)(rd8(O(slot, 0x20)) + 4));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr16(O(slot, 0x14), (uint16_t)(rd16(O(slot, 0x14)) + 4));
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    if (bit8(O(obj, 0x18), 7)) {
        wr32(O(slot, 0x18), 0x2000);
        wr16(O(slot, 0x10), (uint16_t)(rd16(O(slot, 0x10)) + 0x10));
        return;
    }
    wr32(O(slot, 0x18), 0xFFFFE000);
    wr16(O(slot, 0x10), (uint16_t)(rd16(O(slot, 0x10)) + 0xFFF0));
}

/* $02DEFE. Type $1DC, blinking, falling ($2000 a frame), every 8th frame a puff on it, the
 * fourth a ring of 4 (its first angle d2 as the routine before left it, reg_d2), sound $BC and
 * a health pickup (big one time in 8, none when $DB20 is type $1B8). */
void BirdFall(uint16_t obj)
{
    BlinkEveryOther(obj);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x2000);
    if (!rd16(O(obj, 4)) && (int16_t)rd16(O(obj, 0x1C)) >= 0) wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    if (rd16(v_gameFrames) & 7) return;
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr32(O(slot, 8), 0xE953C);
    Spark160(slot);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    ExplosionRing(obj, 2, 4, (uint16_t)reg_d2, 0xE953C);
    QueueSoundUnless2(0xBC);
    if (rd16(0xDB20) == 0x1B8) {
        set8(O(obj, 2), 4);
        return;
    }
    DropHealthMaybeHere(obj, 7);
}
