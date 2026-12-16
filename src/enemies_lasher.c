/* The second boss of stage 13 (type $3C0, from $C620), a core with two eyes about it (kind 2)
 * and eight rings (kind 6, from $C7A0), drifting over a scrolling backdrop, it casts a chain of
 * twelve links (kind 8, from $CDA0) at the player, draws its rings in and out firing shots
 * (kind $A), or sprays the orbiter's small shots. Alien Soldier's instructions, routine by
 * routine. */
#include "game.h"

#define CORE 0xC620u                /* the core's slot */
#define RING(i) ((uint16_t)(0xC7A0u + 0x60u * (i)))
#define LINK(i) ((uint16_t)(0xCDA0u + 0x60u * (i)))
#define BOSS_GONE 0x9416u           /* word, 1 once the boss is dead */
#define BACKDROP_AT 0x9400u         /* long, the backdrop script's place ($32604, frames, each its time and map) */
#define BACKDROP_TIME 0x9404u       /* word, the frame's frames left */
#define CHAIN_ANGLE 0x9406u         /* word, the chain's first angle */
#define CHAIN_DIR 0x9408u           /* word, its side (the links' flip) */
#define CHAIN_STEP 0x940Au          /* word, the angle from link to link */
#define CHAIN_REACH 0x940Cu         /* word, the x the cast reaches ($180 right, $C0 left) */
#define RINGS_TURN 0x940Eu          /* long, the rings' turn a frame (the high word) */
#define RINGS_ROUNDS 0x9412u        /* word, the rings' rounds left */
#define RINGS_SLOT 0x9414u          /* word, the next ring shot's slot */
#define SPRAY_DX 0x032BCEu          /* 5 words, the spray's x offsets... */
#define SPRAY_DY 0x032BD8u          /* ...and y offsets */

/* $0323E2. Type $3C0, by its kind (+$48, the table at $323EE). */
void Lasher(uint16_t obj)
{
    uint16_t kind = rd16(O(obj, 0x48));
    call_object(0x0323EEu + kind + (uint32_t)(int32_t)(int16_t)rom16(0x0323EEu + kind), obj);
}

/* $0323FA. The core, the flash, dead (v_bossHealth 0) before state $1E, BOSS_GONE, the timer
 * stopped and state $1E, then its state (the table at $3242C). */
void LasherCore(uint16_t obj)
{
    /* charged by instruction (the 68000's times), jsr, cmpi.w, bcc.s, tst.w, bne.s, move.w,
     * bset, move.w, then the jump (44) */
    cpu_charge_insn(20);
    FlashColoursDefault();
    uint32_t c = 16;
    if (rd16(O(obj, 4)) >= 0x1E) c += 10;
    else if (rd16(v_bossHealth)) c += 8 + 12 + 10;
    else {
        wr16(BOSS_GONE, 1);
        set8(v_timerStop, 0);
        wr16(O(obj, 4), 0x1E);
        c += 8 + 12 + 8 + 16 + 20 + 16;
    }
    cpu_charge_insn(c + 44);
    BossStateRel(obj, 0x03242C);
}

/* $032584. A part of the boss in `part` (type $3C0, $32 damage) at the core's place. */
void LasherPartInit(uint16_t obj, uint16_t part)
{
    wr16(O(part, 2), 0x8C00);
    wr16(O(part, 0xE), 0x6300);
    wr8(O(part, 0x20), 0x50);
    wr8(O(part, 0x21), 0x40);
    wr32(O(part, 0x2C), 0xFC04FC04);
    wr16(O(part, 0x26), 0x32);
    wr16(part, 0x3C0);
    wr16(O(part, 4), 0);
    wr16(O(part, 0x10), rd16(O(obj, 0x10)));
    wr16(O(part, 0x14), rd16(O(obj, 0x14)));
}

/* $0325C0. Plane B's camera on the core, x $2A8 less its x, y its y less $A8. */
void LasherCamera(uint16_t obj)
{
    wr16(v_camBX, (uint16_t)(0x2A8 - rd16(O(obj, 0x10))));
    wr16(v_camBY, (uint16_t)(rd16(O(obj, 0x14)) - 0xA8));
}

/* an eye set up in `part`, a dot of its own attribute, on the core at angle $100 */
static void lasher_eye(uint16_t obj, uint16_t part, uint16_t attr, uint16_t radius)
{
    LasherPartInit(obj, part);
    wr16(O(part, 0x48), 2);
    wr16(O(part, 8), 0);
    wr16(O(part, 0xA), 0xFCFC);
    wr16(O(part, 0xE), attr);
    wr16(O(part, 0x40), 0x100);
    wr16(O(part, 0x42), radius);
    wr16(O(part, 0x44), obj);
}

/* $03244E. State 0, BOSS_GONE off, at ($200, $100), the camera on it, once no job runs, the
 * backdrop script from its start, plane A by tables, $18 hit points, the box, the map
 * ($32666), in at 2 a frame, the rings' turn 8, the two eyes and the eight rings (at $C0,
 * every eighth of a turn) set up. */
void LasherInit(uint16_t obj)
{
    wr16(BOSS_GONE, 0);
    wr16(O(obj, 0x14), 0x100);
    wr16(O(obj, 0x10), 0x200);
    LasherCamera(obj);
    if ((int16_t)rd16(v_jobKind) < 0) return;
    wr32(BACKDROP_AT, 0x32604);
    wr16(BACKDROP_TIME, 1);
    wr8(v_scrollModeA, 4);
    wr8(O(obj, 0x21), 0x50);
    wr8(O(obj, 0x23), 0x98);
    wr16(O(obj, 0x24), 0x18);
    wr16(O(obj, 2), 0x8C00);
    wr16(O(obj, 8), 0xE00);
    wr16(O(obj, 0xA), 0xF0F8);
    wr16(O(obj, 0xE), 0x632C);
    wr32(O(obj, 0x2C), 0xD828D828);
    wr32(O(obj, 0x28), 0xD030D030);
    wr8(O(obj, 0x20), 0x54);
    wr16(O(obj, 0x26), 0x64);
    DrawChunks(0x32666);
    wr16(O(obj, 0x18), 0xFFFE);
    wr32(RINGS_TURN, 0x80000);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    lasher_eye(obj, O(obj, 0x60), 0x6351, 0x14);
    lasher_eye(obj, O(obj, 0xC0), 0x6352, 0x10);
    uint16_t part = O(obj, 0x120);
    for (int i = 7; i >= 0; i--) {
        part = O(part, 0x60);
        LasherPartInit(obj, part);
        wr16(O(part, 0x48), 6);
        wr16(O(part, 8), 0x500);
        wr16(O(part, 0xA), 0xF8F8);
        wr16(O(part, 0xE), 0x6334);
        wr16(O(part, 0x40), (uint16_t)(i << 6));
        wr16(O(part, 0x42), 0xC0);
        wr16(O(part, 0x44), obj);
    }
}

/* $0325DA. The backdrop's script, each frame its time and a map (the table at $32636), round
 * again at a negative word. */
void LasherBackdrop(uint16_t obj)
{
    (void)obj;
    wr16(BACKDROP_TIME, (uint16_t)(rd16(BACKDROP_TIME) - 1));
    if (rd16(BACKDROP_TIME)) return;
    uint32_t at = rd32(BACKDROP_AT);
    if ((int16_t)rom16(at) < 0) at = 0x32604;
    wr16(BACKDROP_TIME, rom16(at));
    uint16_t map = rom16(at + 2);
    wr32(BACKDROP_AT, at + 4);
    DrawChunks(rom32(0x032636u + map));
}

/* $0326C4. The blue tint ($E0, the component $20, down 8 a frame). */
void LasherTintBlue(uint16_t obj)
{
    (void)obj;
    wr16(v_tintLevel, 0xE0);
    wr8(v_tintFlags, 0x20);
    wr8(v_tintSpeed, 8);
}

/* the red tint */
static void lasher_tint_red(void)
{
    wr16(v_tintLevel, 0xE0);
    wr8(v_tintFlags, 0x80);
    wr8(v_tintSpeed, 8);
}

/* $032676. State 2, the blue tint, in from the right, at x $180, still, the boss message,
 * state 4. */
void LasherEnter(uint16_t obj)
{
    LasherTintBlue(obj);
    LasherCamera(obj);
    LasherBackdrop(obj);
    if (rd16(O(obj, 0x10)) > 0x180) return;
    wr16(O(obj, 0x18), 0);
    MessageStart(3);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $0326A0. State 4, the blue tint until the stage timer is set, then the flash off, +$23 bit 4
 * off, state 6. */
void LasherArrive(uint16_t obj)
{
    LasherTintBlue(obj);
    LasherCamera(obj);
    LasherBackdrop(obj);
    if (rd16(v_stageTimer)) return;
    wr8(v_flashFlags, 0);
    wr8(O(obj, 0x23), rd8(O(obj, 0x23)) & 0xEF);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $0326D8. State 6, by Random's low two bits, 0, the rings (state $10), 2, the spray (state
 * $18), else the chain (state 8). */
void LasherChoose(uint16_t obj)
{
    LasherCamera(obj);
    LasherBackdrop(obj);
    uint16_t r = (uint16_t)(Random() & 3);
    if (!r) { wr16(O(obj, 4), 0x10); return; }
    if (r == 2) { wr16(O(obj, 4), 0x18); return; }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $0327A4. The chain's side, at random, from the left of x $120 it reaches $180, winding
 * from angle $1FC by -2 or from 4 by 2, from the right it reaches $C0, from $104 by 2 or from
 * $FC by -2. -> d5.w (the first angle) */
uint16_t LasherChainSide(uint16_t obj)
{
    uint16_t r = (uint16_t)Random(), a;
    if (rd16(O(obj, 0x10)) < 0x120) {
        if (!(r & 1)) { a = 0x1FC; wr16(CHAIN_STEP, 0xFFFE); wr16(CHAIN_DIR, 2); }
        else { a = 4; wr16(CHAIN_STEP, 2); wr16(CHAIN_DIR, 0xFFFE); }
        wr16(CHAIN_ANGLE, a);
        wr16(CHAIN_REACH, 0x180);
        return a;
    }
    if (!(r & 1)) { a = 0x104; wr16(CHAIN_STEP, 2); wr16(CHAIN_DIR, 2); }
    else { a = 0xFC; wr16(CHAIN_STEP, 0xFFFE); wr16(CHAIN_DIR, 0xFFFE); }
    wr16(CHAIN_ANGLE, a);
    wr16(CHAIN_REACH, 0xC0);
    return a;
}

/* $032708. State 8, the twelve links set up from $CDA0, each on the one before (the first on
 * the core) at the side's angles, radius 0, growing by 1 for $40 frames, the last the head
 * (its art, flipped for the side), its +$4C 3, sound $4B, $40 frames (state $A). */
void LasherChainSpawn(uint16_t obj)
{
    LasherCamera(obj);
    LasherBackdrop(obj);
    uint16_t before = CORE, link = 0xCD40;
    uint16_t a = LasherChainSide(obj);
    for (int i = 11; i >= 0; i--) {
        link = O(link, 0x60);
        LasherPartInit(obj, link);
        wr8(O(link, 0x20), 0x54);
        wr16(O(link, 0x48), 8);
        wr16(O(link, 8), 0x500);
        wr16(O(link, 0xA), 0xF8F8);
        wr16(O(link, 0xE), 0x6334);
        wr16(O(link, 0x4A), 0x40);
        wr16(O(link, 0x4C), 1);
        wr16(O(link, 0x40), a);
        a = (uint16_t)(a + rd16(CHAIN_STEP));
        wr16(O(link, 0x42), 0);
        wr16(O(link, 0x44), before);
        before = link;
    }
    wr16(O(link, 2), 0xCC00);
    wr32(O(link, 8), 0xEBE94);
    wr16(O(link, 0xE), 0x2300);
    if ((int16_t)rd16(CHAIN_DIR) < 0) wr16(O(link, 0xE), rd16(O(link, 0xE)) | 0x1000);
    wr16(O(LINK(0), 0x4C), 3);
    QueueSoundUnless2(0x4B);
    wr16(O(obj, 0x4A), 0x40);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $032836. State $A, the red tint, $40 frames, then the chain folded, each link on the next
 * one at the opposite angle, radius $40, swinging (state 2), the head's art the folded one,
 * the core itself on the first link at the chain's angle reversed, radius $C0, state $C.
 * Plane A shaken (3), sound $53. */
void LasherChainFold(uint16_t obj)
{
    lasher_tint_red();
    LasherCamera(obj);
    LasherBackdrop(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(v_shakeLevelA, 3);
    QueueSoundUnless2(0x53);
    for (int i = 0; i < 12; i++) {
        uint16_t link = LINK(i), next = O(link, 0x60);
        wr16(O(link, 0x42), 0x40);
        wr16(O(link, 0x44), next);
        wr16(O(link, 0x40), rd16(O(next, 0x40)) ^ 0x100);
        wr16(O(link, 4), (uint16_t)(rd16(O(link, 4)) + 2));
    }
    wr32(O(LINK(11), 8), 0xEBEA0);
    wr16(O(obj, 0x40), rd16(CHAIN_ANGLE) ^ 0x100);
    wr16(O(obj, 0x42), 0xC0);
    wr16(O(obj, 0x44), LINK(0));
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $0328C0. State $C, the red tint, the core swinging on the chain at y $100, its radius down
 * by 3, until it reaches the side's x, then the chain back on the core, each link on the one
 * before at the opposite angle and that one's radius, shrinking (state 4) after $10 frames,
 * the head's art, $20 frames (state $E). */
void LasherChainCast(uint16_t obj)
{
    lasher_tint_red();
    TentacleSwing(obj);
    wr16(O(obj, 0x14), 0x100);
    LasherCamera(obj);
    LasherBackdrop(obj);
    wr16(O(obj, 0x42), (uint16_t)(rd16(O(obj, 0x42)) - 3));
    if (rd16(CHAIN_REACH) >= 0x120) {
        if (rd16(O(obj, 0x10)) < 0x180) return;
        wr16(O(obj, 0x10), 0x180);
    } else {
        if (rd16(O(obj, 0x10)) > 0xC0) return;
        wr16(O(obj, 0x10), 0xC0);
    }
    for (int i = 11; i >= 1; i--) {
        uint16_t link = LINK(i), before = O(link, -0x60);
        wr16(O(link, 0x44), before);
        wr16(O(link, 0x40), rd16(O(before, 0x40)) ^ 0x100);
        wr16(O(link, 0x42), rd16(O(before, 0x42)));
        wr16(O(link, 0x4A), 0x10);
        wr16(O(link, 4), (uint16_t)(rd16(O(link, 4)) + 2));
    }
    wr16(O(LINK(0), 0x44), CORE);
    wr16(O(LINK(0), 0x40), rd16(CHAIN_ANGLE));
    wr16(O(LINK(0), 0x42), rd16(O(CORE, 0x42)));
    wr16(O(LINK(0), 0x4A), 0x10);
    wr16(O(LINK(0), 4), (uint16_t)(rd16(O(LINK(0), 4)) + 2));
    wr32(O(LINK(11), 8), 0xEBE94);
    wr16(O(obj, 0x4A), 0x20);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $03297A. State $E, back to y $100 a pixel a frame, $20 frames, then state 6. */
void LasherChainWait(uint16_t obj)
{
    LasherCamera(obj);
    LasherBackdrop(obj);
    if (rd16(O(obj, 0x14)) != 0x100) {
        if (rd16(O(obj, 0x14)) < 0x100) wr16(O(obj, 0x14), (uint16_t)(rd16(O(obj, 0x14)) + 1));
        else wr16(O(obj, 0x14), (uint16_t)(rd16(O(obj, 0x14)) - 1));
    }
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(O(obj, 4), 6);
}

/* $0329A6. State $10, the rings held (state 4), the shots' slots from $CDA0, the turn 8, 4
 * rounds, state $12. */
void LasherRingsStart(uint16_t obj)
{
    LasherCamera(obj);
    LasherBackdrop(obj);
    for (int i = 0; i < 8; i++) wr16(O(RING(i), 4), 4);
    wr16(RINGS_SLOT, LINK(0));
    wr32(RINGS_TURN, 0x80000);
    wr16(RINGS_ROUNDS, 4);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $032ACC. A ring shot's x speed, 3 towards the right from left of x $120, else -3. */
void LasherShotDir(uint16_t obj, uint16_t slot)
{
    if (rd16(O(obj, 0x10)) < 0x120) { wr16(O(slot, 0x18), 3); return; }
    wr16(O(slot, 0x18), 0xFFFD);
}

/* $032A60. A ring shot (kind $A) in the next slot, sound $CC, from the core, across, $28
 * below (state $12) or above, by the core's side. */
void LasherRingShot(uint16_t obj)
{
    QueueSoundUnless2(0xCC);
    uint16_t slot = rd16(RINGS_SLOT);
    wr16(RINGS_SLOT, (uint16_t)(rd16(RINGS_SLOT) + 0x60));
    LasherPartInit(obj, slot);
    wr16(O(slot, 0x48), 0xA);
    wr16(O(slot, 8), 0x500);
    wr16(O(slot, 0xA), 0xF8F8);
    wr16(O(slot, 0xE), 0x6334);
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    LasherShotDir(obj, slot);
    int below = rd16(O(obj, 0x10)) >= 0x120;
    if (rd16(O(obj, 4)) == 0x12) below = !below;
    if (below) wr16(O(slot, 0x14), (uint16_t)(rd16(O(slot, 0x14)) + 0x28));
    else wr16(O(slot, 0x14), (uint16_t)(rd16(O(slot, 0x14)) - 0x28));
}

/* $0329E0. State $12, the rings' turn down by 1 a frame to -$10, then a shot, state $14. */
void LasherRingsIn(uint16_t obj)
{
    LasherCamera(obj);
    LasherBackdrop(obj);
    wr32(RINGS_TURN, rd32(RINGS_TURN) - 0x10000);
    if (rd32(RINGS_TURN) != 0xFFF00000u) return;
    LasherRingShot(obj);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $032A06. State $14, the turn up by 1 a frame, at $10, a shot and state $12 again, at 8, a
 * round done, after the fourth, the rings let go (state 0), $60 frames (state $16). */
void LasherRingsOut(uint16_t obj)
{
    LasherCamera(obj);
    LasherBackdrop(obj);
    wr32(RINGS_TURN, rd32(RINGS_TURN) + 0x10000);
    if (rd32(RINGS_TURN) == 0x80000) {
        wr16(RINGS_ROUNDS, (uint16_t)(rd16(RINGS_ROUNDS) - 1));
        if (rd16(RINGS_ROUNDS)) return;
        for (int i = 0; i < 8; i++) wr16(O(RING(i), 4), 0);
        wr16(O(obj, 0x4A), 0x60);
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        return;
    }
    if (rd32(RINGS_TURN) != 0x100000) return;
    LasherRingShot(obj);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 2));
}

/* $032AE6. State $16, $60 frames, then state 6. */
void LasherRingsEnd(uint16_t obj)
{
    LasherCamera(obj);
    LasherBackdrop(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(O(obj, 4), 6);
}

/* $032AFE. State $18, $200 frames of spray (state $1A). */
void LasherSprayStart(uint16_t obj)
{
    LasherCamera(obj);
    LasherBackdrop(obj);
    wr16(O(obj, 0x4A), 0x200);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $032B92. A spray shot (type $3B8) at the k'th offsets from the core, away from the player's
 * side at 2 a frame. */
void LasherSprayShot(uint16_t obj, uint16_t slot, uint16_t k)
{
    wr16(slot, 0x3B8);
    wr16(O(slot, 0x14), (uint16_t)(rd16(O(obj, 0x14)) + rom16(SPRAY_DY + k)));
    if (rd16(O(obj, 0x10)) >= 0x120) {
        wr16(O(slot, 0x10), (uint16_t)(rd16(O(obj, 0x10)) - rom16(SPRAY_DX + k)));
        wr16(O(slot, 0x18), 0xFFFE);
        return;
    }
    wr16(O(slot, 0x10), (uint16_t)(rd16(O(obj, 0x10)) + rom16(SPRAY_DX + k)));
    wr16(O(slot, 0x18), 2);
}

/* $032B32. Every $80 frames of the spray, three small shots (the orbiter's) at offsets 0-2 or
 * 2-4 in turn. */
void LasherSprayShots(uint16_t obj)
{
    if (rd16(O(obj, 0x4A)) & 0x7F) return;
    uint16_t k = (rd16(O(obj, 0x4A)) & 0x80) ? 4 : 0, end = (uint16_t)(k + 6);
    for (; k != end; k += 2) {
        uint16_t slot, type;
        if (!FreeSlot28Down(&slot, &type)) return;
        OrbiterSmallShot(slot);
        LasherSprayShot(obj, slot, k);
    }
}

/* $032B12. State $1A, spraying $200 frames, then $40 (state $1C). */
void LasherSpray(uint16_t obj)
{
    LasherCamera(obj);
    LasherBackdrop(obj);
    LasherSprayShots(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(O(obj, 0x4A), 0x40);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $032BE2. State $1C, $40 frames, then state 6. */
void LasherSprayEnd(uint16_t obj)
{
    LasherCamera(obj);
    LasherBackdrop(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(O(obj, 4), 6);
}

/* $032BFA. State $1E, dead, no hits, $100 frames (state $20). */
void LasherDie(uint16_t obj)
{
    wr8(O(obj, 0x21), 0);
    wr16(O(obj, 0x4A), 0x100);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $032C0A. State $20, the blue tint and the blasts (GustheadDefeatSparks, its spark in front when of type
 * $88) $100 frames, then the map ($32C5C) drawn and the core gone. */
void LasherDead(uint16_t obj)
{
    LasherTintBlue(obj);
    uint16_t slot = GustheadDefeatSparks(obj);
    if (rd16(slot) == 0x88) wr16(O(slot, 0xE), rd16(O(slot, 0xE)) | 0x8000);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    LasherTintBlue(obj);
    DrawChunks(0x32C5C);
    wr16(O(obj, 2), 0x1000);
}

/* $032C6C. Kind 2, an eye, vanishing with the boss, at the core's angle to the player. */
void LasherEye(uint16_t obj)
{
    OrbiterVanish(obj);
    uint32_t d1, a0;
    wr16(O(obj, 0x40), AngleToPlayer(CORE, &d1, &a0));
    TentacleSwing(obj);
}

/* $032C98. The eye's angle turned by 2 towards the core's angle to the player, unless within
 * 8 of it. d2, the difference. */
void LasherEyeTurn(uint16_t obj)
{
    uint32_t d1, a0;
    uint16_t d = (uint16_t)(AngleToPlayer(CORE, &d1, &a0) - rd16(O(obj, 0x40))) & 0x1FE;
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d;
    if (d < 8 || d >= 0x1F8) return;
    if (d >= 0x100) { wr16(O(obj, 0x40), (uint16_t)(rd16(O(obj, 0x40)) - 2)); return; }
    wr16(O(obj, 0x40), (uint16_t)(rd16(O(obj, 0x40)) + 2));
}

/* $032C86. Kind 4, an eye turning towards the player. */
void LasherEyeTrack(uint16_t obj)
{
    OrbiterVanish(obj);
    LasherEyeTurn(obj);
    wr16(O(obj, 0x40), rd16(O(obj, 0x40)) & 0x1FE);
    TentacleSwing(obj);
}

/* $032CF6. A ring's state 0, turning, the radius down by 1 to $80, then state 2. */
void LasherRingIn(uint16_t obj)
{
    wr16(O(obj, 0x40), (uint16_t)(rd16(O(obj, 0x40)) + rd16(RINGS_TURN)));
    wr16(O(obj, 0x42), (uint16_t)(rd16(O(obj, 0x42)) - 1));
    if (rd16(O(obj, 0x42)) != 0x80) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $032D12. State 2, turning, the radius up by 1 to $A8, then state 0. */
void LasherRingOut(uint16_t obj)
{
    wr16(O(obj, 0x40), (uint16_t)(rd16(O(obj, 0x40)) + rd16(RINGS_TURN)));
    wr16(O(obj, 0x42), (uint16_t)(rd16(O(obj, 0x42)) + 1));
    if (rd16(O(obj, 0x42)) != 0xA8) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 2));
}

/* $032D2E. State 4, turning, the radius up to $A8 and held. */
void LasherRingHold(uint16_t obj)
{
    wr16(O(obj, 0x40), (uint16_t)(rd16(O(obj, 0x40)) + rd16(RINGS_TURN)));
    if (rd16(O(obj, 0x42)) == 0xA8) return;
    wr16(O(obj, 0x42), (uint16_t)(rd16(O(obj, 0x42)) + 1));
}

/* $032CE4. A ring's state (the table at $32CF0). */
void LasherRingState(uint16_t obj)
{
    BossStateRel(obj, 0x032CF0);
}

/* $032CD2. Kind 6, a ring, vanishing with the boss, its state, then on the core at its
 * angle. */
void LasherRing(uint16_t obj)
{
    OrbiterVanish(obj);
    LasherRingState(obj);
    wr16(O(obj, 0x40), rd16(O(obj, 0x40)) & 0x1FE);
    TentacleSwing(obj);
}

/* $032D5C. A link's state 0, the radius out by +$4C, on the one before. */
void LasherLinkGrow(uint16_t obj)
{
    wr16(O(obj, 0x42), (uint16_t)(rd16(O(obj, 0x42)) + rd16(O(obj, 0x4C))));
    TentacleSwing(obj);
}

/* $032D68. State 2, the fold's swing, the radius down by 1, the head ($D1C0) stays. */
void LasherLinkSwing(uint16_t obj)
{
    if (obj == 0xD1C0) return;
    wr16(O(obj, 0x40), rd16(O(obj, 0x40)) & 0x1FE);
    wr16(O(obj, 0x42), (uint16_t)(rd16(O(obj, 0x42)) - 1));
    TentacleSwing(obj);
}

/* $032D80. State 4, the radius in by +$4C, on the one before, $10 frames, then gone. */
void LasherLinkShrink(uint16_t obj)
{
    wr16(O(obj, 0x42), (uint16_t)(rd16(O(obj, 0x42)) - rd16(O(obj, 0x4C))));
    TentacleSwing(obj);
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if (rd16(O(obj, 0x4A))) return;
    wr16(O(obj, 2), 0x1000);
}

/* $032D46. Kind 8, a link, vanishing with the boss, its state (the table at $32D56). */
void LasherLink(uint16_t obj)
{
    OrbiterVanish(obj);
    BossStateRel(obj, 0x032D56);
}

/* $032D9C. Kind $A, a ring shot, hit (+$22 bit 7) but not by the player's shot (bit 4), the
 * burst, else vanishing with the boss, gone off the sides (x outside $60-$1DF). */
void LasherShot(uint16_t obj)
{
    if (bit8(O(obj, 0x22), 7)) {
        clr8(O(obj, 0x22), 7);
        if (!bit8(O(obj, 0x22), 4)) { OrbiterSmallShotHit(obj); return; }
        clr8(O(obj, 0x22), 4);
    }
    OrbiterVanish(obj);
    if (rd16(O(obj, 0x10)) >= 0x60 && rd16(O(obj, 0x10)) < 0x1E0) return;
    wr16(O(obj, 2), 0x1000);
}
