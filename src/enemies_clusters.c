/* Stages 13 and 14's hazards, the droppers (type $3A0) let down by their spawner (type $39C)
 * as the camera climbs, which fly across and let go a cluster bomb (type $3A4) that splits
 * into pieces, each splitting again when hit, in the pad's direction, and the rocks (type
 * $384) their spawner (type $380) drops ahead of the player. A mine the player's shot knocks
 * away becomes a cluster piece (MineKnocked, enemies_pickups.c). Alien Soldier's instructions,
 * routine by routine. */
#include "game.h"

#define CLUSTER_ARTS 0x030814u      /* 8 longs, the pieces' arts by direction (times 4) */
#define CLUSTER_DX 0x0307D4u        /* 8 longs, the pieces' x speeds */
#define CLUSTER_DY 0x0307F4u        /* 8 longs, y speeds */
#define CLUSTER_FLIPS 0x030834u     /* 8 words, the pieces' attribute bits */
#define CLUSTER_SPREAD 0x0309F2u    /* 4 rows of 8 words, a split's directions by piece and the pad's */

/* ---- the droppers' spawner ---- */

/* $0304E4. Type $39C, its state (the table at $304F0). */
void DropperSpawner(uint16_t obj)
{
    BossStateRel(obj, 0x0304F0);
}

/* $0304F4. Set up, unseen, the list of drops at $3055C (+$40). */
void DropperSpawnerInit(uint16_t obj)
{
    wr16(O(obj, 2), 0x6000);
    wr16(O(obj, 0xE), 0x8000);
    wr32(O(obj, 8), 0x1A0F76);
    wr32(O(obj, 0x40), 0x3055C);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $030516. Once the camera's y reaches the next drop's, a dropper (type $3A0) $C0 below where
 * the camera is past it, at the drop's x, the list on. */
void DropperSpawnerWait(uint16_t obj)
{
    uint32_t list = rd32(O(obj, 0x40));
    if (rd16(v_camY) < rom16(list)) return;
    uint16_t slot, type;
    if (!FreeOrSpareSlot(&slot, &type)) {
        wr32(O(obj, 0x40), list + 4);
        return;
    }
    wr16(O(slot, 2), 0xCD00);
    wr16(slot, 0x3A0);
    wr16(O(slot, 0x14), (uint16_t)((uint16_t)(0 - (uint16_t)(rom16(list) - rd16(v_camY))) + 0xC0));
    wr16(O(slot, 0x10), rom16(list + 2));
    wr16(O(slot, 4), 0);
    wr32(O(obj, 0x40), list + 4);
}

/* ---- the droppers ---- */

/* $03057A. Type $3A0, its state (the table at $30586). */
void Dropper(uint16_t obj)
{
    BossStateRel(obj, 0x030586);
}

/* $03058E. Set up, $64 hit points, $80 frames to wait. */
void DropperInit(uint16_t obj)
{
    wr16(O(obj, 2), 0xCD00);
    wr16(O(obj, 0xE), 0xA300);
    wr32(O(obj, 8), 0xEB386);
    wr8(O(obj, 0x20), 0x3C);
    wr16(O(obj, 0x24), 0x64);
    wr8(O(obj, 0x21), 0x40);
    wr32(O(obj, 0x2C), 0xFC04FC04);
    wr32(O(obj, 0x28), 0xF010F010);
    wr16(O(obj, 0x26), 0x28);
    wr16(O(obj, 0x40), 0x80);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $0305D6. On screen (y $100 and over) and its wait out, across at 1.125 a frame, towards
 * the middle (mirrored from x $120 on), $50 frames. */
void DropperWait(uint16_t obj)
{
    if (rd16(O(obj, 0x14)) < 0x100) return;
    if (rd16(O(obj, 0x40))) {
        wr16(O(obj, 0x40), (uint16_t)(rd16(O(obj, 0x40)) - 1));
        return;
    }
    wr32(O(obj, 0x18), 0x12000);
    if (rd16(O(obj, 0x10)) >= 0x120) {
        wr16(O(obj, 0xE), rd16(O(obj, 0xE)) | 0x800);
        wr32(O(obj, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
    }
    wr16(O(obj, 0x40), 0x50);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $030612. With $10 frames left, a cluster bomb of 5 let go $20 ahead, at 0, back the other
 * way for $60 frames. */
void DropperRun(uint16_t obj)
{
    wr16(O(obj, 0x40), (uint16_t)(rd16(O(obj, 0x40)) - 1));
    if (!rd16(O(obj, 0x40))) {
        wr32(O(obj, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
        wr16(O(obj, 0x40), 0x60);
        wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
        return;
    }
    if (rd16(O(obj, 0x40)) != 0x10) return;
    uint16_t x = rd16(O(obj, 0x10)), y = rd16(O(obj, 0x14));
    if (rd16(O(obj, 0x10)) < 0x120) SpawnCluster(obj, 4, 0, (uint16_t)(x + 0x20), y);
    else SpawnCluster(obj, 4, 0x10, (uint16_t)(x - 0x20), y);
}

/* $030660. Its way back done, gone. */
void DropperLeave(uint16_t obj)
{
    wr16(O(obj, 0x40), (uint16_t)(rd16(O(obj, 0x40)) - 1));
    if (rd16(O(obj, 0x40))) return;
    wr16(O(obj, 2), 0x1000);
}

/* ---- the cluster bombs ---- */

/* $030670. A cluster bomb (type $3A4) at (x, y) held by `obj` (+$48, the offset in +$4A/+$4C)
 * for $10 frames, to split into n+1 pieces in direction `dir` (0 right, $10 left), sound $CE. */
uint16_t SpawnCluster(uint16_t obj, uint16_t n, uint16_t dir, uint16_t x, uint16_t y)
{
    uint16_t slot, type;
    if (!FreeSlot28Down(&slot, &type)) return slot;       /* (a0, the last slot looked at) */
    wr16(O(slot, 2), 0xED00);
    wr32(O(slot, 8), 0xE968C);
    wr16(slot, 0x3A4);
    wr16(O(slot, 0x4E), n);
    wr16(O(slot, 0x50), dir);
    wr16(O(slot, 0x48), obj);
    wr16(O(slot, 0x10), x);
    wr16(O(slot, 0x4A), (uint16_t)(x - rd16(O(obj, 0x10))));
    wr16(O(slot, 0x14), y);
    wr16(O(slot, 0x4C), (uint16_t)(y - rd16(O(obj, 0x14))));
    wr8(O(slot, 0x20), 0);
    wr16(O(slot, 0xE), (uint16_t)(0x480 | rd16(v_shotPriority) | rom16(CLUSTER_FLIPS + (dir >> 1))));
    wr16(slot, 0x3A4);
    wr16(O(slot, 4), 0);
    wr16(O(slot, 0x46), 0x10);
    QueueSoundUnless2(0xCE);
    return slot;
}

/* $0306EA. Type $3A4, its state (the table at $306F6). */
void Cluster(uint16_t obj)
{
    BossStateRel(obj, 0x0306F6);
}

/* a piece moved by the whole part of three times a speed (its first frames at once) */
static void cluster_advance(uint16_t piece, uint16_t at, uint16_t speed_at)
{
    uint32_t v = rd32(O(piece, speed_at));
    wr16(O(piece, at), (uint16_t)(rd16(O(piece, at)) + (uint16_t)((v * 3) >> 16)));
}

/* $030844. The last piece spawned (`piece`) gets the bomb's list of pieces (+$54, their count
 * +$4E in +$52), a +$21 of $40 and a +$26 of $28. */
void ClusterShare(uint16_t obj, uint16_t piece)
{
    wr8(O(piece, 0x21), 0x40);
    wr16(O(piece, 0x26), 0x28);
    uint16_t n = rd16(O(obj, 0x4E));
    wr16(O(piece, 0x52), n);
    for (uint16_t i = 0; i <= n; i++) wr16(O(piece, 0x54 + 2 * i), rd16(O(obj, 0x54 + 2 * i)));
}

/* $030702. State 0, held at its offset from the holder, after +$46 frames, gone, and its n+1
 * pieces (state 2) spread from it by the direction's speeds (CLUSTER_DX/DY, times 3 at once),
 * each waiting 6k+1 frames, the last gets the list of them (ClusterShare). */
void ClusterHeld(uint16_t obj)
{
    uint16_t holder = rd16(O(obj, 0x48));
    wr16(O(obj, 0x10), (uint16_t)(rd16(O(holder, 0x10)) + rd16(O(obj, 0x4A))));
    wr16(O(obj, 0x14), (uint16_t)(rd16(O(holder, 0x14)) + rd16(O(obj, 0x4C))));
    wr16(O(obj, 0x46), (uint16_t)(rd16(O(obj, 0x46)) - 1));
    if (rd16(O(obj, 0x46))) return;
    uint16_t flags = rd16(O(obj, 2)) & 0xDFFF;
    wr16(O(obj, 2), 0x1000);
    uint16_t dir = rd16(O(obj, 0x50)), n = rd16(O(obj, 0x4E)), slot = 0, type;
    for (uint16_t k = 0; k <= n; k++) {
        uint16_t i = (uint16_t)(n - k);
        if (!FreeSlot28Down(&slot, &type)) return;
        wr16(O(slot, 2), flags);
        wr32(O(slot, 0x2C), 0xFF01FF01);
        wr32(O(slot, 0x28), 0xF808F808);
        wr16(O(slot, 0x50), dir);
        wr8(O(slot, 0x20), 0);
        wr16(O(slot, 0xE), rd16(O(obj, 0xE)));
        wr16(slot, 0x3A4);
        wr16(O(slot, 4), 2);
        wr16(O(slot, 0x46), (uint16_t)(6 * i + 1));
        wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
        wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
        wr32(O(slot, 8), rom32(CLUSTER_ARTS + dir));
        wr32(O(slot, 0x48), rom32(CLUSTER_DX + dir));
        wr32(O(slot, 0x4C), rom32(CLUSTER_DY + dir));
        cluster_advance(slot, 0x10, 0x48);
        cluster_advance(slot, 0x14, 0x4C);
        wr16(O(obj, 0x54 + 2 * k), slot);
    }
    ClusterShare(obj, slot);
}

/* $0308E8. State 2, after its wait, off at the speeds kept in +$48/+$4C, for $40 frames. */
void ClusterWait(uint16_t obj)
{
    wr16(O(obj, 0x46), (uint16_t)(rd16(O(obj, 0x46)) - 1));
    if (rd16(O(obj, 0x46))) return;
    wr32(O(obj, 0x18), rd32(O(obj, 0x48)));
    wr32(O(obj, 0x1C), rd32(O(obj, 0x4C)));
    wr16(O(obj, 0x46), 0x40);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $030868. The pad's direction as a step of 4, 0 right, 4 up-right, 8 up, $C up-left, $10
 * left, $14 down-left, $18 down, $1C down-right, neither side held, the player's facing
 * (+$E bit 11) decides. -> d4.w */
uint16_t PadDirection(void)
{
    if (bit8(v_padHeld, 3)) {
        if (bit8(v_padHeld, 0)) return 0xC;
        if (bit8(v_padHeld, 1)) return 0x14;
        return 0x10;
    }
    if (bit8(v_padHeld, 3)) {           /* the 68k tests the same bit again, never taken */
        if (bit8(v_padHeld, 0)) return 4;
        if (bit8(v_padHeld, 1)) return 0x1C;
        return 0;
    }
    if (bit8(v_padHeld, 0)) return 8;
    if (bit8(v_padHeld, 1)) return 0x18;
    if (rd16(PLAYER_OBJ + 0xE) & 0x800) return 0x10;
    return 0;
}

/* $030908. State 4, flying $40 frames, then gone. Hit (bit 7 of +$22) and with bit 4 of +$22
 * set, all the listed pieces gone, and as many new ones (state 6, $40 frames) from here in the
 * directions CLUSTER_SPREAD gives for the pad's direction, damage by the difficulty. */
void ClusterFly(uint16_t obj)
{
    wr16(O(obj, 0x46), (uint16_t)(rd16(O(obj, 0x46)) - 1));
    if (!rd16(O(obj, 0x46))) { wr16(O(obj, 2), 0x1000); return; }
    if (!bit8(O(obj, 0x22), 7)) return;
    clr8(O(obj, 0x22), 7);
    if (!bit8(O(obj, 0x22), 4)) return;
    clr8(O(obj, 0x22), 4);
    uint16_t flags = rd16(O(obj, 2)), n = rd16(O(obj, 0x52));
    for (uint16_t i = 0; i <= n; i++) wr16(O(rd16(O(obj, 0x54 + 2 * i)), 2), 0x1000);
    uint16_t dir = PadDirection();
    for (uint16_t k = 0; k <= n; k++) {
        uint16_t i = (uint16_t)(n - k), slot, type;
        if (!FreeSlot28Down(&slot, &type)) return;
        wr16(O(slot, 2), flags);
        wr8(O(slot, 0x22), 0);
        wr8(O(slot, 0x21), 1);
        DamageByDifficultyAt(slot);
        wr16(slot, 0x3A4);
        wr8(O(slot, 0x20), 0);
        wr16(O(slot, 4), 6);
        wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
        wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
        uint16_t d = rom16(CLUSTER_SPREAD + (uint16_t)((i << 4) + (dir >> 1)));
        wr32(O(slot, 8), rom32(CLUSTER_ARTS + d));
        wr32(O(slot, 0x18), rom32(CLUSTER_DX + d));
        wr32(O(slot, 0x1C), rom32(CLUSTER_DY + d));
        wr16(O(slot, 0xE), (uint16_t)(0x480 | rd16(v_shotPriority) | rom16(CLUSTER_FLIPS + (d >> 1))));
        cluster_advance(slot, 0x10, 0x18);
        cluster_advance(slot, 0x14, 0x1C);
        wr16(O(slot, 0x46), 0x40);
    }
}

/* $030A76. Hit (bit 7 of +$22), bursting (state 8), the burst's art and attribute, no
 * speeds, sound $BC. */
void ClusterHit(uint16_t obj)
{
    if (!bit8(O(obj, 0x22), 7)) return;
    clr8(O(obj, 0x22), 7);
    wr8(O(obj, 0x22), 0);
    wr16(O(obj, 0xE), 0x8480);
    wr16(O(obj, 2), 0xEC00);
    wr32(O(obj, 8), 0xE9850);
    wr16(O(obj, 0xC), 0);
    wr8(O(obj, 0x21), 0);
    QueueSoundUnless2(0xBC);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    wr16(O(obj, 4), 8);
}

/* $030A42. State 6, a piece of a split, bursting when hit, gone after its frames. */
void ClusterPiece(uint16_t obj)
{
    ClusterHit(obj);
    wr16(O(obj, 0x46), (uint16_t)(rd16(O(obj, 0x46)) - 1));
    if (!rd16(O(obj, 0x46))) wr16(O(obj, 2), 0x1000);
}

/* $030A4E. State 8, the burst, gone at its animation's end (+$C $80 and over). */
void ClusterBurst(uint16_t obj)
{
    if (rd16(O(obj, 0xC)) < 0x80) return;
    wr16(O(obj, 2), 0x1000);
}

/* $030A60. State $A, a knocked mine, falling ($2000 a frame more), bursting when hit, gone
 * after its frames. */
void ClusterKnocked(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x2000);
    ClusterHit(obj);
    wr16(O(obj, 0x46), (uint16_t)(rd16(O(obj, 0x46)) - 1));
    if (!rd16(O(obj, 0x46))) wr16(O(obj, 2), 0x1000);
}

/* $030B24. The damage `slot` does (+$26), $64 on the harder difficulties, $C8 on the easiest. */
void DamageByDifficultyAt(uint16_t slot)
{
    if (rd16(v_difficulty)) { wr16(O(slot, 0x26), 0x64); return; }
    wr16(O(slot, 0x26), 0xC8);
}

/* ---- the rocks and their spawner ---- */

/* $030B3A. Type $380, its state (the table at $30B46). */
void RockSpawner(uint16_t obj)
{
    BossStateRel(obj, 0x030B46);
}

/* $030B4A. Set up, unseen, the list of drops (+$40) by the difficulty, $30BC6, or $30C54 on
 * the easiest. */
void RockSpawnerInit(uint16_t obj)
{
    wr16(O(obj, 2), 0x6000);
    wr16(O(obj, 0xE), 0x8000);
    wr32(O(obj, 8), 0x1A0F76);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    if (!rd16(v_difficulty)) { wr32(O(obj, 0x40), 0x30C54); return; }
    wr32(O(obj, 0x40), 0x30BC6);
}

/* $030B7E. While the player stands (no y speed) with the camera at least the list's next
 * height above the player's y, rocks (type $384) at the places that follow, up to a negative
 * word, the list on past it. */
void RockSpawnerWait(uint16_t obj)
{
    /* charged by instruction (the 68000's times, the fit was 42, its first path's) */
    if (rd32(PLAYER_OBJ + 0x1C)) {
        cpu_charge_insn(16 + 10 + 16);
        return;
    }
    uint16_t d = (uint16_t)(rd16(v_camY) - rd16(PLAYER_OBJ + 0x14));
    uint32_t list = rd32(O(obj, 0x40));
    cpu_charge_insn(16 + 12 + 12 + 12 + 16 + 8);
    if (d < rom16(list)) {
        cpu_charge_insn(10 + 16);
        return;
    }
    cpu_charge_insn(12);
    list += 2;
    for (;;) {
        uint16_t slot, type;
        cpu_charge_insn(20);
        if (!FreeOrSpareSlot(&slot, &type)) {
            cpu_charge_insn(10);
            do {
                list += 4;
                cpu_charge_insn(8 + 8 + ((int16_t)rom16(list) >= 0 ? 10 : 8));
            } while ((int16_t)rom16(list) >= 0);
            cpu_charge_insn(16 + 16);
            wr32(O(obj, 0x40), list);
            return;
        }
        wr16(slot, 0x384);
        wr16(O(slot, 0x10), rom16(list));
        wr16(O(slot, 0x14), rom16(list + 2));
        wr16(O(slot, 4), 0);
        list += 4;
        cpu_charge_insn(8 + 12 + 16 + 16 + 16 + 8 + ((int16_t)rom16(list) < 0 ? 8 : 10));
        if ((int16_t)rom16(list) < 0) break;
    }
    cpu_charge_insn(16 + 16);
    wr32(O(obj, 0x40), list);
}

/* $030CBE. Type $384, its state (the table at $30CCA). */
void Rock(uint16_t obj)
{
    BossStateRel(obj, 0x030CCA);
}

/* $030CCE. Set up, $800 hit points, the box $E817E818, falling at once. */
void RockInit(uint16_t obj)
{
    wr16(O(obj, 2), 0xCD00);
    wr16(O(obj, 0xE), 0xA300);
    wr32(O(obj, 8), 0xEB36E);
    wr8(O(obj, 0x20), 0);
    wr16(O(obj, 0x24), 0x800);
    wr8(O(obj, 0x21), 0xC0);
    wr32(O(obj, 0x2C), 0xF40CF40C);
    wr32(O(obj, 0x28), 0xE817E818);
    wr8(O(obj, 0x23), 0x10);
    wr16(O(obj, 0x26), 0x28);
    wr16(O(obj, 0x44), 0);
    wr16(O(obj, 0x46), 0xFFFF);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $030D20. Falling ($4000 a frame more) but for a wait (+$44). On the ground $18 below, plane
 * A shaken (level 3), sound $53, up to the cell's top and bouncing at half the speed, the
 * first time it waits $18 frames (+$46 -1 until then). Else gone below y $180. */
void RockFall(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4000);
    if (rd16(O(obj, 0x44))) {
        wr16(O(obj, 0x44), (uint16_t)(rd16(O(obj, 0x44)) - 1));
        return;
    }
    uint16_t x = 0, y = 0x18, word;
    if (!TileNear(obj, &x, &y, &word)) {
        if (rd16(O(obj, 0x14)) < 0x180) return;
        wr16(O(obj, 2), 0x1000);
        return;
    }
    wr16(v_shakeLevelA, 3);
    QueueSoundUnless2(0x53);
    wr32(O(obj, 0x40), rd32(O(obj, 0x1C)));
    AlignUp(obj, y);
    wr32(O(obj, 0x1C), (uint32_t)-((int32_t)rd32(O(obj, 0x40)) >> 1));
    if ((int16_t)rd16(O(obj, 0x46)) >= 0) { wr16(O(obj, 0x44), 0x18); return; }
    wr16(O(obj, 0x46), 0);
}
