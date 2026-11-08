/* Stage 10's and 12's small enemies, the birds' droppings (type $2BC), the hopper (type $2C0,
 * its fall $2C4), the jumper that springs from below (type $2CC, its fall $2D0), and the riders
 * that the object at $DB20 (type $1B8) carries (the spawner $2E0, the rider $2E4). Alien
 * Soldier's instructions, routine by routine. */
#include "game.h"

#define SINE_TABLE  0x01B514u   /* words, $200 bytes a turn, x's from +0, y's from -$80 */
#define CARRIER     0xDB20u     /* the object the riders go with (type $1B8) */
#define HOPPER_TILES 0x8278u    /* word, the hopper's tile word (v_artTiles + $A) */

/* lea table(pc,d0.w),a0, adda.w (a0),a0, jmp (a0) */
static void jump_rel(uint32_t table, uint16_t index, uint16_t obj)
{
    uint32_t at = table + (uint32_t)(int32_t)(int16_t)index;
    call_object(at + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}

/* blinking, shown on the frames +$49 bit 0 is set */
static void blink(uint16_t obj)
{
    set8(O(obj, 2), 7);
    if (!bit8(O(obj, 0x49), 0)) clr8(O(obj, 2), 7);
}

/* loc_2E416. Off the bottom, a puff (sub_2A79C) with the art $1A0E96, thrown up $28000. */
static void puff_falling(uint16_t obj)
{
    sub_2A79C(obj);
    wr32(O(obj, 8), 0x1A0E96);
    wr16(O(obj, 0xE), 0xC000);
    wr32(O(obj, 0x1C), 0xFFFD8000);
}

/* ---- the droppings (type $2BC) ---- */

/* $02DF7E. Type $2BC, by +4 (the table at $2DF8A). */
void Dropping(uint16_t obj)
{
    jump_rel(0x02DF8Au, rd16(O(obj, 4)), obj);
}

/* $02DF8E. Set up (in front when the carrier is about). */
void DroppingStart(uint16_t obj)
{
    wr16(O(obj, 2), 0x8F00);
    wr16(O(obj, 0xE), 0x44C8);
    wr16(O(obj, 8), 0x500);
    wr16(O(obj, 0xA), 0xF8F8);
    wr8(O(obj, 0x21), 0x80);
    wr8(O(obj, 0x23), 0x80);
    wr32(O(obj, 0x2C), 0xFE02FE02);
    wr32(O(obj, 0x28), 0xF808F808);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    if (rd16(CARRIER) == 0x1B8) wr16(O(obj, 0xE), rd16(O(obj, 0xE)) | 0x8000);
    DroppingFall(obj);
}

/* $02DFD4. Falling ($2000 a frame). Hit, or (with the carrier) on the carrier's $100 wide top,
 * or (without it) on the ground, an explosion of $C8 (sub_2A2A2). With the carrier, past y
 * $150, a puff thrown up. */
void DroppingFall(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x2000);
    int b6 = bit8(O(obj, 0x22), 6);
    clr8(O(obj, 0x22), 6);
    if (b6) goto splat;
    int b7 = bit8(O(obj, 0x22), 7);
    clr8(O(obj, 0x22), 7);
    if (b7) goto splat;
    if (rd16(CARRIER) == 0x1B8) {
        if ((uint16_t)(rd16(O(CARRIER, 0x14)) - 8) > rd16(O(obj, 0x14))
            || rd16(O(CARRIER, 0x10)) > rd16(O(obj, 0x10))
            || (uint16_t)(rd16(O(CARRIER, 0x10)) + 0x100) < rd16(O(obj, 0x10))) {
            if ((int16_t)rd16(O(obj, 0x14)) < 0x150) return;
            puff_falling(obj);
            return;
        }
    } else {
        uint16_t x = 0, y = 0, word;
        if (!TerrainAtFrom(obj, &x, &y, &word)) return;
    }
splat:
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    wr16(O(obj, 0x26), 0xC8);
    sub_2A2A2(obj);
}

/* ---- the hopper (type $2C0) ---- */

/* $02E048. Its look and boxes, +$27, +$25 and +$5A (times 16) from the table at $2E096 by
 * `kind`. */
void HopperInit(uint16_t obj, uint16_t kind)
{
    wr16(O(obj, 2), 0xEF00);
    wr16(O(obj, 0xE), (uint16_t)(rd16(HOPPER_TILES) | rd16(v_shotPriority)));
    wr8(O(obj, 0x20), 0x48);
    wr8(O(obj, 0x21), 0xC0);
    wr32(O(obj, 0x2C), 0xFC04FC04);
    wr32(O(obj, 0x28), 0xF010F010);
    uint32_t t = 0x02E096u + (uint32_t)(int32_t)(int16_t)kind;
    wr8(O(obj, 0x27), rom8(t));
    wr8(O(obj, 0x25), rom8(t + 1));
    wr16(O(obj, 0x5A), (uint16_t)(rom8(t + 2) << 4));
}

/* $02E09A. The pose +$5C's art (the table at $2E0AE). */
void HopperArt(uint16_t obj)
{
    uint16_t pose = rd16(O(obj, 0x5C));
    if (!pose) return;
    wr32(O(obj, 8), rom32(0x02E0AEu + (uint32_t)(int32_t)(int16_t)(uint16_t)(pose - 4)));
    wr16(O(obj, 0xC), 0);
}

/* loc_2E242. Shot down, type $2C4, harmless, thrown up and back. */
static void hopper_hit(uint16_t obj)
{
    wr16(obj, 0x2C4);
    wr16(O(obj, 0x24), 0);
    wr8(O(obj, 0x21), 0);
    wr8(O(obj, 0x22), 0);
    wr32(O(obj, 8), 0xEB2B4);
    wr16(O(obj, 0xC), 0);
    wr16(O(obj, 0x48), 0x10);
    wr32(O(obj, 0x1C), 0xFFFB2000);
    wr32(O(obj, 0x18), 0xFFFEA000);
    if (bit8(O(obj, 0xE), 3)) wr32(O(obj, 0x18), 0 - rd32(O(obj, 0x18)));
}

/* $02E0BE. Type $2C0. After its first frame, shot to nothing or the spawns stopped, it falls,
 * touched by the player (not a spent shot), a puff (sound $BC, sub_2A79C). Then its state (the
 * table at $2E12E), its art, its facing. */
void Hopper(uint16_t obj)
{
    if (rd16(O(obj, 4))) {
        if ((int16_t)rd16(O(obj, 0x24)) < 0 || (int16_t)rd16(v_spawnDelay) >= 0) { hopper_hit(obj); return; }
        int touched = bit8(O(obj, 0x22), 7);
        clr8(O(obj, 0x22), 7);
        if (touched) {
            if (bit8(O(obj, 0x22), 4)) { hopper_hit(obj); return; }
            QueueSoundUnless2(0xBC);
            wr32(O(obj, 0x18), 0);
            wr32(O(obj, 0x1C), 0);
            wr32(O(obj, 8), 0xE953C);
            wr16(O(obj, 0xC), 0);
            sub_2A79C(obj);
            return;
        }
        Random();
        wr16(O(obj, 6), 0);
    }
    HopperState(obj);
    HopperArt(obj);
    BirdFace(obj);
}

/* $02E11E. No new pose, the state (the table at $2E12E). */
void HopperState(uint16_t obj)
{
    wr16(O(obj, 0x5C), 0);
    jump_rel(0x02E12Eu, rd16(O(obj, 4)), obj);
}

/* $02E13A. Set up at x $1E0 (+$5F bit 0, $70), 3 hops of 3 rounds. */
void HopperStart(uint16_t obj)
{
    HopperInit(obj, 0);
    wr16(O(obj, 0x5C), 0xC);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x4A), 3);
    wr16(O(obj, 0x4C), 3);
    if (!bit8(O(obj, 0x5F), 0)) {
        wr16(O(obj, 0x10), 0x1E0);
        return;
    }
    wr16(O(obj, 0x10), 0x70);
}

/* $02E16E. State 2, in the air ($4000 a frame), landed, still (pose $10, $A frames). */
void HopperAir(uint16_t obj)
{
    TerrainSides(obj);
    if (!bit8(O(obj, 0x1C), 7)) {
        TerrainDown(obj);
        if (bit8(O(obj, 6), 0)) {
            wr32(O(obj, 0x18), 0);
            wr16(O(obj, 0x5C), 0x10);
            wr16(O(obj, 0x48), 0xA);
            wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
            return;
        }
    }
    TerrainUpRising(obj);
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x4000);
}

/* $02E1B0. State 4, landed, the next hop, or after a round's last (rounds left) a rest of $21
 * frames (pose 4, state $A). */
void HopperLanded(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    if (rd16(O(obj, 0x4C))) {
        wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
        if (!rd16(O(obj, 0x4A))) {
            wr16(O(obj, 0x5C), 4);
            wr16(O(obj, 0x48), 0x20);
            wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 6));
            return;
        }
    }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02E1DA. State 6, crouching (pose 8, $A frames). */
void HopperCrouch(uint16_t obj)
{
    wr16(O(obj, 0x5C), 8);
    wr16(O(obj, 0x48), 0xA);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02E1EC. State 8, a hop (up $60000) toward the player, away in the last round. */
void HopperHop(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 6));
    uint16_t dx, dy;
    uint32_t one;
    PlayerDistance(obj, &dx, &dy, &one);
    if ((int16_t)dx < 0) wr32(O(obj, 0x18), 0xFFFE0000);
    else wr32(O(obj, 0x18), 0x20000);
    wr16(O(obj, 0x5C), 0xC);
    wr32(O(obj, 0x1C), 0xFFFA0000);
    if (!rd16(O(obj, 0x4C))) wr32(O(obj, 0x18), 0 - rd32(O(obj, 0x18)));
}

/* $02E22C. State $A, the rest, then a round less, 3 hops. */
void HopperRest(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 0x4C), (uint16_t)(rd16(O(obj, 0x4C)) - 1));
    wr16(O(obj, 0x4A), 3);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 4));
}

/* $02E282. Type $2C4, falling ($5C00 a frame), blinking, then an explosion, sound $BC and a
 * health pickup (big one time in 8). */
void HopperFall(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x5C00);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) { blink(obj); return; }
    SpawnExplosionUp(obj);
    QueueSoundUnless2(0xBC);
    DropHealthMaybeHere(obj, 7);
}

/* ---- the jumper (type $2CC) and the rider (type $2E4) ---- */

/* $02E2BE. Their look and boxes (in front), +$27, +$25 and +$5A (times 16) from the table at
 * $2E304 by `kind`. */
void JumperInit(uint16_t obj, uint16_t kind)
{
    wr16(O(obj, 2), 0xEF00);
    wr16(O(obj, 0xE), 0x8000);
    wr8(O(obj, 0x20), 0x10);
    wr32(O(obj, 0x2C), 0xFE02FE02);
    wr32(O(obj, 0x28), 0xF808F808);
    uint32_t t = 0x02E304u + (uint32_t)(int32_t)(int16_t)kind;
    wr8(O(obj, 0x27), rom8(t));
    wr8(O(obj, 0x25), rom8(t + 1));
    wr16(O(obj, 0x5A), (uint16_t)(rom8(t + 2) << 4));
}

/* loc_2E30C. The pose +$5C's art (the table at $2E320). */
static void jumper_art(uint16_t obj)
{
    uint16_t pose = rd16(O(obj, 0x5C));
    if (!pose) return;
    wr32(O(obj, 8), rom32(0x02E320u + (uint32_t)(int32_t)(int16_t)(uint16_t)(pose - 4)));
    wr16(O(obj, 0xC), 0);
}

/* loc_2E43A. Touched (not by a spent shot, not shot to nothing), a puff (sound $BC). Else
 * type $2D0, harmless, up $48000. */
static void jumper_hit(uint16_t obj)
{
    if ((int16_t)rd16(O(obj, 0x24)) >= 0 && !bit8(O(obj, 0x22), 4)) {
        wr32(O(obj, 0x18), 0);
        wr32(O(obj, 0x1C), 0);
        QueueSoundUnless2(0xBC);
        wr32(O(obj, 8), 0xE953C);
        wr16(O(obj, 0xC), 0);
        sub_2A79C(obj);
        return;
    }
    wr16(O(obj, 4), 0);
    wr16(obj, 0x2D0);
    wr16(O(obj, 0x48), 0x10);
    wr16(O(obj, 0x24), 0);
    wr8(O(obj, 0x21), 0);
    wr8(O(obj, 0x22), 0);
    wr32(O(obj, 0x1C), 0xFFFB8000);
}

/* the jumper's and the rider's first test after their first frame, shot to nothing, the spawns
 * stopped, or touched, 1 */
static int jumper_done(uint16_t obj)
{
    if ((int16_t)rd16(O(obj, 0x24)) < 0 || (int16_t)rd16(v_spawnDelay) >= 0) return 1;
    int touched = bit8(O(obj, 0x22), 7);
    clr8(O(obj, 0x22), 7);
    return touched;
}

/* $02E328. Type $2CC, its end, or its state (the table at $2E368) and its art. */
void Jumper(uint16_t obj)
{
    if (rd16(O(obj, 4))) {
        if (jumper_done(obj)) { jumper_hit(obj); return; }
        Random();
        wr16(O(obj, 6), 0);
    }
    JumperState(obj);
    jumper_art(obj);
}

/* $02E358. No new pose, the state (the table at $2E368). */
void JumperState(uint16_t obj)
{
    wr16(O(obj, 0x5C), 0);
    jump_rel(0x02E368u, rd16(O(obj, 4)), obj);
}

/* $02E376. Set up. */
void JumperStart(uint16_t obj)
{
    JumperInit(obj, 0);
    wr16(O(obj, 0x5C), 4);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    JumperWait(obj);
}

/* $02E386. Waiting for the player within $60, then rising $20000 a frame. */
void JumperWait(uint16_t obj)
{
    uint16_t dx, dy;
    uint32_t one;
    if (PlayerDistance(obj, &dx, &dy, &one) >= 0x60) return;
    wr32(O(obj, 0x1C), 0xFFFE0000);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02E3A2. Rising above y $150. */
void JumperRise(uint16_t obj)
{
    if (rd16(O(obj, 0x14)) < 0x150) wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02E3B0. Clear of the terrain, a spring up ($48000), across at a random sine times 8,
 * dangerous (pose 8). */
void JumperSpring(uint16_t obj)
{
    uint16_t x = 0, y = 0, word;
    if (TerrainAtFrom(obj, &x, &y, &word)) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr8(O(obj, 0x21), 0xC0);
    wr32(O(obj, 0x1C), 0xFFFB8000);
    wr16(O(obj, 0x5C), 8);
    uint16_t a = (uint16_t)((rd8(v_random) & 0xFF) * 2);
    wr32(O(obj, 0x18), (uint32_t)(int32_t)(int16_t)rom16(SINE_TABLE + a) << 3);
}

/* $02E3F4. Falling ($2000 a frame), coming down, upside down, past y $150, a puff thrown up. */
void JumperFall(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x2000);
    if (bit8(O(obj, 0x1C), 7)) return;
    wr16(O(obj, 0xE), rd16(O(obj, 0xE)) | 0x1000);
    if ((int16_t)rd16(O(obj, 0x14)) < 0x150) return;
    puff_falling(obj);
}

/* $02E490. Type $2D0, falling ($5C00 a frame), blinking, then an explosion, sound $BC and a
 * health pickup (big one time in 16, none with the carrier). */
void JumperEnd(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x5C00);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) { blink(obj); return; }
    SpawnExplosionUp(obj);
    QueueSoundUnless2(0xBC);
    if (rd16(CARRIER) == 0x1B8) {
        set8(O(obj, 2), 4);
        return;
    }
    DropHealthMaybeHere(obj, 15);
}

/* $02E4DC. Type $2E0, gone ($1000) when the spawns stop, its state (the table at $2E50A), at the
 * carrier's place, from state 4, now and then (every $100 or $200 frames) a bird coming up from
 * below (type $90, +$5E 1). */
void RiderSpawner(uint16_t obj)
{
    if ((int16_t)rd16(v_spawnDelay) >= 0) {
        wr16(O(obj, 2), 0x1000);
        return;
    }
    RiderSpawnerState(obj);
    wr32(O(obj, 0x10), rd32(O(CARRIER, 0x10)));
    wr32(O(obj, 0x14), rd32(O(CARRIER, 0x14)));
    if (rd16(O(obj, 4)) < 4) return;
    if (rd8(v_random) & 3) {
        if (rd16(v_gameFrames) & 0x1FF) return;
    } else if (rd16(v_gameFrames) & 0xFF) {
        return;
    }
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot, 0x90);
    wr16(O(slot, 0x5E), 1);
    wr16(O(slot, 0x14), 0xB0);
}

/* $02E4FE. By +4 (the table at $2E50A). */
void RiderSpawnerState(uint16_t obj)
{
    jump_rel(0x02E50Au, rd16(O(obj, 4)), obj);
}

/* $02E518. Hidden. */
void RiderSpawnerStart(uint16_t obj)
{
    wr16(O(obj, 2), 0xD00);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02E524. Waiting for the carrier's state 6 or later, then $100 frames. */
void RiderSpawnerWait(uint16_t obj)
{
    if (rd16(CARRIER) != 0x1B8 || rd16(O(CARRIER, 4)) < 6) return;
    wr16(O(obj, 0x48), 0x100);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02E540. The wait. */
void RiderSpawnerDelay(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (!rd16(O(obj, 0x48))) wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02E54C. A slot kept (type $10) at +$4A. */
void RiderSpawnerKeep(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot, 0x10);
    wr16(O(obj, 0x4A), slot);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02E562. Once the carrier is down at y $140, the kept slot a rider (type $2E4), $38 frames
 * climbing on, $50 to $CF across. */
void RiderSpawnerSend(uint16_t obj)
{
    if (rd16(O(obj, 0x14)) < 0x140) return;
    uint16_t slot = rd16(O(obj, 0x4A));
    wr16(slot, 0x2E4);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(slot, 0x4E), 0x38);
    wr16(O(slot, 0x4C), (uint16_t)((rd16(v_random) & 0x7F) + 0x50));
}

/* $02E58E. $40 frames. */
void RiderSpawnerPause(uint16_t obj)
{
    wr16(O(obj, 0x48), 0x40);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02E59A. Then the next rider (state 6). */
void RiderSpawnerNext(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (!rd16(O(obj, 0x48))) wr16(O(obj, 4), 6);
}

/* $02E5EA. Type $2E4, its end, or its state (the table at $2E62A) and its art. */
void Rider(uint16_t obj)
{
    if (rd16(O(obj, 4))) {
        if (jumper_done(obj)) { jumper_hit(obj); return; }
        Random();
        wr16(O(obj, 6), 0);
    }
    RiderState(obj);
    jumper_art(obj);
}

/* $02E61A. No new pose, the state (the table at $2E62A, the last two are the jumper's fall and
 * an rts). */
void RiderState(uint16_t obj)
{
    wr16(O(obj, 0x5C), 0);
    jump_rel(0x02E62Au, rd16(O(obj, 4)), obj);
}

/* $02E634. Set up, harmless, behind the carrier's front. */
void RiderStart(uint16_t obj)
{
    JumperInit(obj, 4);
    wr8(O(obj, 0x20), 0);
    wr8(O(obj, 0x21), 0x80);
    wr8(O(obj, 0x23), 0x40);
    wr16(O(obj, 2), 0xED00);
    wr16(O(obj, 0x5C), 4);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    RiderClimb(obj);
}

/* $02E65C. Climbing on (+$4E down to 0), then $40 frames on it. */
void RiderClimb(uint16_t obj)
{
    RiderOnCarrier(obj);
    wr16(O(obj, 0x4E), (uint16_t)(rd16(O(obj, 0x4E)) - 1));
    if (rd16(O(obj, 0x4E))) return;
    wr16(O(obj, 0x48), 0x40);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02E672. At the carrier's place plus (+$4C, +$4E). */
void RiderOnCarrier(uint16_t obj)
{
    wr32(O(obj, 0x10), rd32(O(CARRIER, 0x10)));
    wr32(O(obj, 0x14), rd32(O(CARRIER, 0x14)));
    wr16(O(obj, 0x10), (uint16_t)(rd16(O(obj, 0x10)) + rd16(O(obj, 0x4C))));
    wr16(O(obj, 0x14), (uint16_t)(rd16(O(obj, 0x14)) + rd16(O(obj, 0x4E))));
}

/* $02E690. On it, then a jump off (up $48000, left $20000), dangerous (pose 8). */
void RiderRide(uint16_t obj)
{
    RiderOnCarrier(obj);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr8(O(obj, 0x21), (uint8_t)(rd8(O(obj, 0x21)) | 0x40));
    wr16(O(obj, 2), 0xEF00);
    wr32(O(obj, 0x1C), 0xFFFB8000);
    wr16(O(obj, 0x5C), 8);
    wr32(O(obj, 0x18), 0xFFFE0000);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}
