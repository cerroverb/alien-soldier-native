/* The soldiers that walk the ground (type $1C, its jump into view $2B0, its fall when shot $1D4),
 * the mine thrower (type $44), the debris shower (type $348), the spawner that drops soldiers on
 * the ground ahead (run every frame), and the walking enemies' shared moves. Alien Soldier's
 * instructions, routine by routine. */
#include "game.h"

#define WALKER_ARTS  0x02C550u  /* the soldier's art, a long per pose (by +$5C, from 4) */
#define THROWER_ARTS 0x02C984u  /* the mine thrower's */
#define TROOPER_ARTS 0x02CA90u  /* the trooper's (enemies_troopers.c) */
#define GROUND_MAP   0x0000u    /* the stage's map words in work RAM ($FF0000) */
#define GROUND_KINDS 0x7800u    /* the tiles' kinds ($FF7800) */
#define SPAWN_STEP   0x8114u    /* word, the spawner's state, even */
#define SPAWN_WAIT   0x8116u    /* word, its frames to the next try */

/* movea.w table(pc,d0.w),a0, adda.l #base,a0, jmp (a0) */
static void jump_from(uint32_t base, uint32_t table, uint16_t index, uint16_t obj)
{
    uint32_t at = table + (uint32_t)(int32_t)(int16_t)index;
    call_object(base + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}

/* lea table(pc,d0.w),a0, adda.w (a0),a0, jmp (a0) */
static void jump_rel(uint32_t table, uint16_t index, uint16_t obj)
{
    uint32_t at = table + (uint32_t)(int32_t)(int16_t)index;
    call_object(at + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}

/* the art of the pose +$5C (4, 8, ..., 0 leaves it), the animation from its start */
static void pose_art(uint16_t obj, uint32_t arts)
{
    uint16_t pose = rd16(O(obj, 0x5C));
    if (!pose) return;
    wr32(O(obj, 8), rom32(arts + (uint32_t)(int32_t)(int16_t)(uint16_t)(pose - 4)));
    wr16(O(obj, 0xC), 0);
}

/* ---- the debris shower (type $348) ---- */

/* $02C256. Type $348 in the slot, `time` frames of puffs over a `w` by `h` box (powers of two)
 * about the object, the first after up to $1F frames. */
void DebrisSpawn(uint16_t slot, uint16_t time, uint16_t w, uint16_t h)
{
    wr16(slot, 0x348);
    wr16(O(slot, 2), 0xF40);
    wr16(O(slot, 0x4A), time);
    wr16(O(slot, 0x4C), w);
    wr16(O(slot, 0x4E), h);
    Random();
    wr16(O(slot, 0x48), rd16(v_random) & 0x1F);
}

/* $02C280. Type $348, its time out, freed ($1000), else its state (the table at $2C29A). */
void Debris(uint16_t obj)
{
    wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) - 1));
    if ((int16_t)rd16(O(obj, 0x4A)) < 0) {
        wr16(O(obj, 2), 0x1000);
        return;
    }
    jump_rel(0x02C29Au, rd16(O(obj, 4)), obj);
}

/* $02C2A0. The first wait. */
void DebrisWait(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) < 0) wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02C2AC. A puff (sub_2A79E, $E953C or $E95DC by the random number) somewhere in the box, one
 * time in two with sound $BB, 8 frames to the next. */
void DebrisPuff(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    Random();
    if (bit8(v_random, 0)) QueueSoundUnless2(0xBB);
    Spark88(slot);
    if (bit8(v_random + 2, 0)) wr32(O(slot, 8), 0xE953C);
    else wr32(O(slot, 8), 0xE95DC);
    /* d0's high byte is the one sub_2A79E left, its attribute word's ($480 | v_shotPriority) */
    uint16_t d = (uint16_t)(((0x480 | rd16(v_shotPriority)) & 0xFF00) | rd8(v_random));
    uint16_t w = rd16(O(obj, 0x4C));
    d &= (uint16_t)(w - 1);
    d = (uint16_t)(d - (w >> 1) + rd16(O(obj, 0x10)));
    wr16(O(slot, 0x10), d);
    /* the y, the random byte masked by the height itself, not the height less one */
    uint16_t h = rd16(O(obj, 0x4E));
    d = (uint16_t)((d & 0xFF00) | rd8(v_random + 1));
    d &= h;
    d = (uint16_t)(d - (h >> 1) + rd16(O(obj, 0x14)));
    wr16(O(slot, 0x14), d);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)(h >> 1);
    wr16(O(obj, 0x50), 8);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02C32C. The wait between two puffs. */
void DebrisPuffWait(uint16_t obj)
{
    wr16(O(obj, 0x50), (uint16_t)(rd16(O(obj, 0x50)) - 1));
    if (!rd16(O(obj, 0x50))) wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 2));
}

/* ---- the soldiers' spawner ---- */

/* $02C33A. Each frame but while paused, the spawner's state (the table at $2C354 from $2C35A by
 * $8114, nothing, the start, the wait). */
void WalkerSpawner(void)
{
    /* charged by instruction (tst.b abs.w 12, bmi.s, rts 16, movea.w # 8, move.w abs.w 12,
     * movea.w (d8,pc,Xn) 14, adda.l # 16, jmp (a0) 8), the median was 80 */
    if ((int8_t)rd8(v_pauseFlags) < 0) { cpu_charge_insn(12 + 10 + 16); return; }
    cpu_charge_insn(12 + 8 + 8 + 12 + 14 + 16 + 8);
    call68k(0x02C35Au + (uint32_t)(int32_t)(int16_t)rom16(0x02C354u + (uint32_t)(int32_t)(int16_t)rd16(SPAWN_STEP)));
}

/* $02C360. The start, $A0 frames to the first. */
void WalkerSpawnerStart(void)
{
    wr16(SPAWN_STEP, (uint16_t)(rd16(SPAWN_STEP) + 2));
    wr16(SPAWN_WAIT, 0xA0);
    WalkerSpawnerWait();
}

/* $02C36A. The wait, then, $20 to $9F frames on, a soldier (type $1C, +$5F $B) in a free one of
 * the 4 slots from $CE00, at x $1D0 (or $70) on the ground found from y $158 up, one left of
 * x $120 has +$5F bit 7. */
void WalkerSpawnerWait(void)
{
    wr16(SPAWN_WAIT, (uint16_t)(rd16(SPAWN_WAIT) - 1));
    if ((int16_t)rd16(SPAWN_WAIT) >= 0) return;
    WalkerSpawnDelay();
    uint16_t slot;
    if (!WalkerSlot(&slot)) return;
    uint16_t x = WalkerSpawnX();
    wr16(v_scratch, rd16(v_random));
    wr16(v_scratch, rd16(v_scratch) & 1);
    uint16_t y;
    if (!GroundSpot(x, 0x158, &y)) return;
    wr16(slot, 0x1C);
    wr8(O(slot, 0x5F), 0xB);
    wr16(O(slot, 0x10), x);
    wr16(O(slot, 0x14), (uint16_t)(y - 0x20));
    if ((int16_t)(rd16(O(slot, 0x10)) - 0x120) < 0) set8(O(slot, 0x5F), 7);
}

/* $02C3BC. $20 to $9F frames to the next try. */
void WalkerSpawnDelay(void)
{
    wr16(SPAWN_WAIT, (uint16_t)((rd16(v_random) & 0x7F) + 0x20));
}

/* $02C3CE. The x a soldier comes in at, $1D0, $70 one time in four when not on the easiest
 * setting, the camera not going right 2 or more and the player at x $C0 or more. */
uint16_t WalkerSpawnX(void)
{
    if (rd16(v_difficulty) && (int16_t)(rd16(v_camDX) - 2) < 0
        && (int16_t)(rd16(O(PLAYER_OBJ, 0x10)) - 0xC0) >= 0 && !(rd8(v_random) & 3))
        return 0x70;
    return 0x1D0;
}

/* $02C3F8. A free one of the 4 slots from $CE00, cleared, 1 (Z set), else 0. */
int WalkerSlot(uint16_t *slot)
{
    uint16_t a = 0xCE00;
    for (int n = 3; n >= 0; n--) {
        if (!rd16(a)) {
            ClearSlot(a);
            *slot = a;
            return 1;
        }
        a = (uint16_t)(a + 0x60);
    }
    *slot = a;
    return 0;
}

/* $02C4A2. The map word's index for (x - off, y - off) on the screen, *row its row's part. */
uint16_t MapIndex(uint16_t x, uint16_t y, uint16_t off, uint16_t *row)
{
    uint16_t i = (uint16_t)((int16_t)(uint16_t)(x - off + rd16(v_camX)) >> 2) & 0x7E;
    *row = (uint16_t)((uint16_t)(y - off - rd16(v_camY)) << 4) & 0x1F80;
    reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)(i + *row);
    return (uint16_t)(i + *row);
}

/* $02C41C. Up from y, 24 rows of 8, the ground under x - $10 and x + $10 both solid, then 7 rows
 * not, the v_scratch'th such place (from 0) is the one, 1 (Z set) and *y_found the solid rows'
 * top's y. Else 0. */
int GroundSpot(uint16_t x, uint16_t y, uint16_t *y_found)
{
    int16_t clear = -1;
    uint16_t row;
    uint16_t right = MapIndex((uint16_t)(x + 0x10), y, 0x80, &row);
    uint16_t left = MapIndex((uint16_t)(x - 0x10), y, 0x80, &row);
    for (int n = 23; n >= 0; n--) {
        if ((rd8((uint16_t)(GROUND_KINDS + (rd16((uint16_t)(GROUND_MAP + left)) & 0x7FF))) & 0xFE)
            && (rd8((uint16_t)(GROUND_KINDS + (rd16((uint16_t)(GROUND_MAP + right)) & 0x7FF))) & 0xFE)) {
            clear = 0;
            *y_found = y;
        } else if (clear >= 0) {
            clear++;
            if (clear - 7 >= 0) {
                wr16(v_scratch, (uint16_t)(rd16(v_scratch) - 1));
                if ((int16_t)rd16(v_scratch) < 0) {
                    reg_d2 = (reg_d2 & 0xFFFF0000u) | left;
                    return 1;
                }
                clear = -1;
            }
        }
        y = (uint16_t)(y - 8);
        left = (uint16_t)(left - 0x80) & 0x1FFE;
        right = (uint16_t)(right - 0x80) & 0x1FFE;
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | left;
    return 0;
}

/* ---- the soldier (type $1C) ---- */

/* $02C4DC. The soldier's look and boxes, +$27, +$25 and +$5A (times 16) from the table at $2C538
 * by `kind`. */
void WalkerInit(uint16_t obj, uint16_t kind)
{
    wr16(O(obj, 2), 0xEF00);
    wr16(O(obj, 0xE), (uint16_t)(rd16(v_artTiles) | rd16(v_shotPriority)));
    if (bit8(O(obj, 0x5F), 7)) clr8(O(obj, 0xE), 3);
    wr8(O(obj, 0x20), 0x48);
    wr8(O(obj, 0x21), 0xC0);
    wr32(O(obj, 0x2C), 0xF010F808);
    wr32(O(obj, 0x28), 0xE420E818);
    uint32_t t = 0x02C538u + (uint32_t)(int32_t)(int16_t)kind;
    wr8(O(obj, 0x27), rom8(t));
    wr8(O(obj, 0x25), rom8(t + 1));
    wr16(O(obj, 0x5A), (uint16_t)(rom8(t + 2) << 4));
}

/* $02C564. Faster the way it faces, $2000 a frame up to $20000. */
void WalkerAccelerate(uint16_t obj)
{
    /* charged by instruction (btst #,d16 16, move.l d16,d0 16, cmpi.l #,d0 14, move.l #,d16 24,
     * addi.l/subi.l #,d0 16, move.l d0,d16 16), the fit was 122 */
    int32_t v = (int32_t)rd32(O(obj, 0x18));
    if (!bit8(O(obj, 0xE), 3)) {
        if (v >= 0 && (int32_t)((uint32_t)v - 0x20000) >= 0) {
            cpu_charge_insn(16 + 8 + 16 + 8 + 14 + 8 + 24 + 16);
            wr32(O(obj, 0x18), 0x20000);
            return;
        }
        cpu_charge_insn(16 + 8 + 16 + (v < 0 ? 10 : 8 + 14 + 10) + 16 + 16 + 16);
        wr32(O(obj, 0x18), (uint32_t)v + 0x2000);
        return;
    }
    if (v < 0 && (int32_t)((uint32_t)v - 0xFFFE0000u) < 0) {
        cpu_charge_insn(16 + 10 + 16 + 8 + 14 + 8 + 24 + 16);
        wr32(O(obj, 0x18), 0xFFFE0000);
        return;
    }
    cpu_charge_insn(16 + 10 + 16 + (v >= 0 ? 10 : 8 + 14 + 10) + 16 + 16 + 16);
    wr32(O(obj, 0x18), (uint32_t)v - 0x2000);
}

/* $02C5B4. Slowing, $3800 a frame toward 0. */
void WalkerSlow(uint16_t obj)
{
    /* charged by instruction (move.l d16,d0 16, cmpi.l #,d0 14, subi.l/addi.l #,d0 16, move.l
     * d0,d16 16, clr.l d16 24), the fit was 44 */
    int32_t v = (int32_t)rd32(O(obj, 0x18));
    if (!v) { cpu_charge_insn(16 + 10 + 16); return; }
    if (v > 0) {
        if ((int32_t)((uint32_t)v - 0x3800) >= 0) {
            cpu_charge_insn(16 + 8 + 8 + 14 + 8 + 16 + 16 + 16);
            wr32(O(obj, 0x18), (uint32_t)v - 0x3800);
            return;
        }
        cpu_charge_insn(16 + 8 + 8 + 14 + 10 + 24 + 16);
    } else if ((int32_t)((uint32_t)v - 0xFFFFC800u) < 0) {
        cpu_charge_insn(16 + 8 + 10 + 14 + 8 + 16 + 16 + 16);
        wr32(O(obj, 0x18), (uint32_t)v + 0x3800);
        return;
    } else cpu_charge_insn(16 + 8 + 10 + 14 + 10 + 24 + 16);
    wr32(O(obj, 0x18), 0);
}

/* loc_2C5EA. A shot (sub_2B210) from its gun, 24 ahead and 6 up, the way it faces, its speed 9,
 * more on the harder settings. */
static void walker_shoot(uint16_t obj)
{
    /* by instruction, jsr abs.l 20, beq.s, moveq, moveq, move.w abs.w 12, move.b d16 12, subq.w,
     * move.w #, btst #,d16 16, bne.s (moveq, neg.w), move.w abs.w 12, asr.w #1 8, addi.w #, jmp
     * abs.l 12 */
    uint16_t slot, type;
    cpu_charge_insn(20);
    if (!FreeSlot28(&slot, &type)) { cpu_charge_insn(8 + 16); return; }
    cpu_charge_insn(10 + 4 + 4 + 12 + 12 + 4 + 8 + 16 + (bit8(O(obj, 0xE), 3) ? 10 : 8 + 4 + 4) + 12 + 8 + 8 + 12);
    uint16_t dx = (uint16_t)-24, dy = (uint16_t)-6;
    uint16_t look = (uint16_t)(((rd16(v_shotPriority) & 0xFF00) | rd8(O(obj, 0x20))) - 4);
    uint16_t angle = 0x100;
    if (!bit8(O(obj, 0xE), 3)) {
        angle = 0;
        dx = (uint16_t)-(int16_t)dx;
    }
    uint16_t speed = (uint16_t)(((int16_t)rd16(v_difficulty) >> 1) + 9);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | look;
    AimedShot(slot, obj, dx, dy, look, angle, speed);
}

/* $02C622. Shot down, type $1D4, harmless, thrown up and back ($15000 or -$15000 across). */
void WalkerHit(uint16_t obj)
{
    wr16(obj, 0x1D4);
    wr16(O(obj, 0x24), 0);
    wr8(O(obj, 0x21), 0);
    wr8(O(obj, 0x22), 0);
    wr32(O(obj, 8), 0xE9E80);
    wr16(O(obj, 0xC), 0);
    wr16(O(obj, 0x48), 0x10);
    wr16(O(obj, 0x4A), 0);
    wr32(O(obj, 0x1C), 0xFFFB2000);
    wr32(O(obj, 0x18), 0xFFFEA000);
    if (bit8(O(obj, 0xE), 3)) wr32(O(obj, 0x18), 0 - rd32(O(obj, 0x18)));
}

/* $02C666. Type $1D4, falling ($5C00 a frame) and blinking $11 frames, then an explosion and,
 * unless +$4A is set, a health pickup in its place (big one time in 8). */
void WalkerFall(uint16_t obj)
{
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x5C00);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) {
        set8(O(obj, 2), 7);
        if (!bit8(O(obj, 0x49), 0)) clr8(O(obj, 2), 7);
        return;
    }
    SpawnExplosionUp(obj);
    if (rd16(O(obj, 0x4A))) {
        set8(O(obj, 2), 4);
        return;
    }
    DropHealthMaybeHere(obj, 7);
}

/* $02C6A8. Type $1C, the soldier. After its first frame, shot to nothing (+$24 negative), the
 * spawns stopped (v_spawnDelay not negative), touched by the player (+$4A one more) or its
 * time (+$5A) long out, it falls (WalkerHit), else its time down ($13 into +$5E once out).
 * Then its state (WalkerState) and its pose's art. */
void Walker(uint16_t obj)
{
    /* charged by instruction (tst.w d16 12, tst.w abs.w 12, btst #,d16 16, cmpi.w #,d16 16,
     * subq.w/addq.w d16 16, jsr abs.l 20, clr.w d16 16, bsr 18, the art 38, or 86 with a pose),
     * paid before each call, the fit was 170 on entry, 84 on leaving */
    uint32_t c = 12;
    if (rd16(O(obj, 4))) {
        c += 8 + 12;
        if ((int16_t)rd16(O(obj, 0x24)) < 0) { cpu_charge_insn(c + 10); WalkerHit(obj); return; }
        c += 12 + 12;
        if ((int16_t)rd16(v_spawnDelay) >= 0) { cpu_charge_insn(c + 10); WalkerHit(obj); return; }
        c += 12 + 16;
        if (bit8(O(obj, 0x22), 7)) {
            c += 8 + 16;
            if (!bit8(O(obj, 0x22), 4)) {
                cpu_charge_insn(c + 8 + 18);
                WalkerHit(obj);
                cpu_charge_insn(16 + 16);
                wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) + 1));
                return;
            }
        }
        c += 10 + 16;
        if ((int16_t)(rd16(O(obj, 0x5A)) - 0xFF00) < 0) { cpu_charge_insn(c + 10); WalkerHit(obj); return; }
        c += 12 + 16;
        wr16(O(obj, 0x5A), (uint16_t)(rd16(O(obj, 0x5A)) - 1));
        if ((int16_t)rd16(O(obj, 0x5A)) < 0) { c += 8 + 16; wr16(O(obj, 0x5E), 0x13); }
        else c += 10;
        cpu_charge_insn(c + 20);
        Random();
        c = 16;
        wr16(O(obj, 6), 0);
    } else c += 10;
    cpu_charge_insn(c + 18);
    WalkerState(obj);
    cpu_charge_insn(10 + (rd16(O(obj, 0x5C)) ? 12 + 8 + 4 + 30 + 16 + 16 : 12 + 10 + 16));
    WalkerArt(obj);
}

/* loc_2C53C. The soldier's pose's art. */
void WalkerArt(uint16_t obj)
{
    pose_art(obj, WALKER_ARTS);
}

/* $02C6FE. No new pose, the state's routine (the table at $2C712 from $2C71E by +4). */
void WalkerState(uint16_t obj)
{
    cpu_charge_insn(16 + 12 + 14 + 16 + 8);   /* by instruction, to the jmp (adda.l #, 16, the fit was 68) */
    wr16(O(obj, 0x5C), 0);
    jump_from(0x02C71Eu, 0x02C712u, rd16(O(obj, 4)), obj);
}

static void walker_walk(uint16_t obj);
static void walker_turn(uint16_t obj);
static void walker_turn_set(uint16_t obj);
static void walker_check_player(uint16_t obj);
static void walker_fall(uint16_t obj);
static void walker_jump(uint16_t obj);
static void walker_air(uint16_t obj);

/* $02C71E. State 0, set up, then walking. */
void WalkerStart(uint16_t obj)
{
    cpu_charge_insn(4 + 18);   /* by instruction, moveq, bsr.w (the fit was 22 on entry) */
    WalkerInit(obj, 0);
    walker_walk(obj);
}

/* loc_2C724. To walking (state 2, pose 4) for 8 to $47 frames, with +$5F bit 0, turning. */
static void walker_walk(uint16_t obj)
{
    if (bit8(O(obj, 0x5F), 0)) { cpu_charge_insn(16 + 10); walker_turn(obj); return; }
    cpu_charge_insn(16 + 12 + 16 + 16 + 12 + 8 + 8 + 12);
    wr16(O(obj, 4), 2);
    wr16(O(obj, 0x5C), 4);
    wr16(O(obj, 0x48), (uint16_t)((rd16(v_random) & 0x3F) + 8));
    WalkerWalk(obj);
}

/* $02C74A. State 2, slowing on the ground, until it turns, in the air, it falls. */
void WalkerWalk(uint16_t obj)
{
    /* charged by instruction (subq.w d16 16, bmi.w, bsr.w 18, btst #,d16 16, beq.w), paid before
     * each call, the fit was 46 on entry, 120 on leaving */
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) < 0) { cpu_charge_insn(16 + 10); walker_turn(obj); return; }
    cpu_charge_insn(16 + 12 + 18);
    TerrainSidesDown(obj);
    if (!bit8(O(obj, 6), 0)) { cpu_charge_insn(16 + 10); walker_fall(obj); return; }
    cpu_charge_insn(16 + 12 + 18);
    WalkerSlow(obj);
    walker_check_player(obj);
}

/* loc_2C764. The player within $78, firing (+$5F bit 2), within $50, jumping (bit 3). */
static void walker_check_player(uint16_t obj)
{
    uint16_t dx, dy;
    uint32_t one;
    /* by instruction, jsr abs.l 20, cmpi.w #,d0, bpl.s, btst #,d16 16, bne.w, rts */
    cpu_charge_insn(20);
    uint16_t d = PlayerDistance(obj, &dx, &dy, &one);
    uint32_t c = 8;
    if ((int16_t)(d - 0x78) < 0) {
        c += 8 + 16;
        if (bit8(O(obj, 0x5F), 2)) { cpu_charge_insn(c + 10); WalkerFireStart(obj); return; }
        c += 12;
    } else c += 10;
    c += 8;
    if ((int16_t)(d - 0x50) < 0) {
        c += 8 + 16;
        if (bit8(O(obj, 0x5F), 3)) { cpu_charge_insn(c + 10); walker_jump(obj); return; }
        c += 12;
    } else c += 10;
    cpu_charge_insn(c + 16);
}

/* loc_2C78C. To running (state 4, pose 8) for $80 to $FF frames, facing the player (not with
 * +$5F bit 4), its time out, facing left. */
static void walker_turn(uint16_t obj)
{
    /* by instruction, btst #,d16 16, bne.w, bsr.w 18, bra.w */
    if (!bit8(O(obj, 0x5F), 4)) {
        cpu_charge_insn(16 + 12 + 18);
        FacePlayer(obj);
        cpu_charge_insn(10);
    } else cpu_charge_insn(16 + 10);
    walker_turn_set(obj);
}

/* loc_2C79E */
static void walker_turn_set(uint16_t obj)
{
    /* by instruction, move.w #,d16 16 twice, move.w abs.w 12, andi.w, addi.w, move.w d1,d16 12,
     * tst.w d16 12, bpl.s, bset #,d16 20 */
    cpu_charge_insn(16 + 16 + 12 + 8 + 8 + 12 + 12 + ((int16_t)rd16(O(obj, 0x5A)) < 0 ? 8 + 20 : 10));
    wr16(O(obj, 4), 4);
    wr16(O(obj, 0x5C), 8);
    wr16(O(obj, 0x48), (uint16_t)((rd16(v_random) & 0x7F) + 0x80));
    if ((int16_t)rd16(O(obj, 0x5A)) < 0) set8(O(obj, 0xE), 3);
    WalkerRun(obj);
}

/* $02C7C6. State 4, running (for good with +$5F bit 0), back to walking when its time is out.
 * A wall ahead turns it about (stopped), or it jumps (+$5F bit 1), in the air, it falls. */
void WalkerRun(uint16_t obj)
{
    /* charged by instruction (btst #,d16 16, subq.w d16 16, bsr.w 18, eori.w #,d16 20, clr.l d16
     * 24), paid before each call, the fit was 44 on entry, 208 on leaving */
    uint32_t c = 16;
    if (!bit8(O(obj, 0x5F), 0)) {
        c += 12 + 16;
        wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
        if ((int16_t)rd16(O(obj, 0x48)) < 0) { cpu_charge_insn(c + 10); walker_walk(obj); return; }
        c += 12;
    } else c += 10;
    cpu_charge_insn(c + 18);
    TerrainSidesDown(obj);
    if (!bit8(O(obj, 6), 0)) { cpu_charge_insn(16 + 10); walker_fall(obj); return; }
    c = 16 + 12 + 16;
    int wall;
    if (bit8(O(obj, 0xE), 3)) { wall = bit8(O(obj, 7), 0); c += 10 + 16; }
    else { wall = bit8(O(obj, 7), 1); c += 8 + 16 + (wall ? 10 : 0); }
    if (wall) {
        c += 8 + 16;
        if (bit8(O(obj, 0x5F), 1)) { cpu_charge_insn(c + 10); walker_jump(obj); return; }
        c += 12 + 20 + 24;
        wr16(O(obj, 0xE), rd16(O(obj, 0xE)) ^ 0x800);
        wr32(O(obj, 0x18), 0);
    } else c += 10;
    cpu_charge_insn(c + 18);
    WalkerAccelerate(obj);
    cpu_charge_insn(10);
    walker_check_player(obj);
}

/* loc_2C81C. Off the ground, up $12000, half its speed across. */
static void walker_fall(uint16_t obj)
{
    cpu_charge_insn(24 + 16 + 10 + 16 + 10);   /* by instruction, move.l #,d16, move.l d16,d0, asr.l #1, move.l d0,d16, bra.s */
    wr32(O(obj, 0x1C), 0xFFFEE000);
    wr32(O(obj, 0x18), (uint32_t)((int32_t)rd32(O(obj, 0x18)) >> 1));
    walker_air(obj);
}

/* loc_2C830. A jump, up $58000, $18000 the way it faces. */
static void walker_jump(uint16_t obj)
{
    cpu_charge_insn(24 + 24 + 18);   /* by instruction, two move.l #,d16, bsr.w */
    wr32(O(obj, 0x1C), 0xFFFA8000);
    wr32(O(obj, 0x18), 0xFFFE8000);
    SpeedFacing(obj);
    walker_air(obj);
}

/* loc_2C844. To the air (state 6, pose $14). */
static void walker_air(uint16_t obj)
{
    cpu_charge_insn(16 + 16);   /* by instruction, two move.w #,d16 */
    wr16(O(obj, 4), 6);
    wr16(O(obj, 0x5C), 0x14);
    WalkerAir(obj);
}

/* $02C850. State 6, in the air, falling, landed, it crouches $15 frames (state 8, pose $C). */
void WalkerAir(uint16_t obj)
{
    /* charged by instruction (jsr abs.l 20, bsr.w 18, jmp abs.l 12, btst #,d16 16, three move.w
     * #,d16 16), paid before each call, the fit was 20 on entry, 90 on leaving */
    cpu_charge_insn(20);
    TerrainSidesTall(obj);
    cpu_charge_insn(18);
    if (FallGravity(obj)) {
        cpu_charge_insn(10 + 12);
        TerrainUpRising(obj);
        return;
    }
    cpu_charge_insn(8 + 20);
    TerrainDownFalling(obj);
    if (!bit8(O(obj, 6), 0)) { cpu_charge_insn(16 + 12 + 16); return; }
    cpu_charge_insn(16 + 10 + 16 + 16 + 16);
    wr16(O(obj, 4), 8);
    wr16(O(obj, 0x5C), 0xC);
    wr16(O(obj, 0x48), 0x14);
    WalkerLand(obj);
}

/* $02C886. State 8, crouched, slowing, then turning (to running). */
void WalkerLand(uint16_t obj)
{
    /* charged by instruction (subq.w d16 16, bsr.w 18, btst #,d16 16, bra.w), paid before each
     * call, the fit was 46 on entry, 38 on leaving */
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) < 0) { cpu_charge_insn(16 + 10); walker_turn(obj); return; }
    cpu_charge_insn(16 + 12 + 18);
    TerrainSidesDown(obj);
    if (!bit8(O(obj, 6), 0)) { cpu_charge_insn(16 + 10); walker_fall(obj); return; }
    cpu_charge_insn(16 + 12 + 10);
    WalkerSlow(obj);
}

/* loc_2C8A0. To firing (state $A, pose $10) for $37 frames. */
void WalkerFireStart(uint16_t obj)
{
    cpu_charge_insn(16 + 16 + 16);   /* by instruction, three move.w #,d16 */
    wr16(O(obj, 4), 0xA);
    wr16(O(obj, 0x5C), 0x10);
    wr16(O(obj, 0x48), 0x36);
    WalkerFire(obj);
}

/* $02C8B2. State $A, slowing, a shot at $1E frames left, facing the player the frames before
 * $10, then walking. */
void WalkerFire(uint16_t obj)
{
    /* charged by instruction (subq.w d16 16, bsr.w 18, btst #,d16 16, cmpi.w #,d16 16, bra.w and
     * bpl.w into the next routine), paid before each call, the fit was 46 on entry, 102 on
     * leaving */
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) < 0) { cpu_charge_insn(16 + 10); walker_walk(obj); return; }
    cpu_charge_insn(16 + 12 + 18);
    TerrainSidesDown(obj);
    if (!bit8(O(obj, 6), 0)) { cpu_charge_insn(16 + 10); walker_fall(obj); return; }
    cpu_charge_insn(16 + 12 + 18);
    WalkerSlow(obj);
    if (rd16(O(obj, 0x48)) == 0x1E) { cpu_charge_insn(16 + 8 + 10); walker_shoot(obj); return; }
    if ((int16_t)(rd16(O(obj, 0x48)) - 0x10) >= 0) { cpu_charge_insn(16 + 10 + 16 + 10); FacePlayer(obj); return; }
    cpu_charge_insn(16 + 10 + 16 + 12 + 16);
}

/* ---- the soldier jumping into view (type $2B0) ---- */

/* $02C8E4. Type $2B0, its state, its pose's art. */
void WalkerArrive(uint16_t obj)
{
    WalkerArriveState(obj);
    pose_art(obj, WALKER_ARTS);
}

/* $02C8EA. No new pose, the state (the table at $2C8FE from $2C902). */
void WalkerArriveState(uint16_t obj)
{
    wr16(O(obj, 0x5C), 0);
    jump_from(0x02C902u, 0x02C8FEu, rd16(O(obj, 4)), obj);
}

/* $02C902. Set up, a soldier's look, harmless, in front, $25 frames. */
void WalkerArriveStart(uint16_t obj)
{
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    WalkerInit(obj, 0);
    wr16(O(obj, 0x48), 0x24);
    wr8(O(obj, 0x21), 0);
    wr8(O(obj, 0x20), 0x7C);
    wr16(O(obj, 0x5C), 4);
    clr8(O(obj, 0xE), 7);
    WalkerArriveWait(obj);
}

/* $02C928. Then a soldier (type $1C). */
void WalkerArriveWait(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(obj, 0x1C);
    WalkerInit(obj, 0);
}

/* ---- the mine thrower (type $44) ---- */

/* $02C93A. Its look and boxes. */
void ThrowerInit(uint16_t obj)
{
    wr16(O(obj, 2), 0xE300);
    wr16(O(obj, 0xE), (uint16_t)(rd16(v_artTiles + 2) | rd16(v_shotPriority)));
    wr8(O(obj, 0x20), 0x48);
    wr8(O(obj, 0x21), 0xC0);
    wr16(O(obj, 0x26), 0x2A);
    wr32(O(obj, 0x2C), 0xE818F010);
    wr32(O(obj, 0x28), 0xE21EE818);
}

/* $02C990. Type $44, hit, it stops, shot to nothing, an explosion and a health pickup (big
 * one time in 4). Else its state and its pose's art. */
void Thrower(uint16_t obj)
{
    if (rd8(O(obj, 0x21))) {
        wr16(O(obj, 6), 0);
        if ((int16_t)rd16(O(obj, 0x24)) < 0) {
            SpawnExplosionBurst(obj);
            DropHealthMaybeHere(obj, 3);
            return;
        }
    }
    ThrowerState(obj);
    pose_art(obj, THROWER_ARTS);
}

/* $02C9B4. No new pose, the state (the table at $2C9C8 from $2C9D0). */
void ThrowerState(uint16_t obj)
{
    wr16(O(obj, 0x5C), 0);
    jump_from(0x02C9D0u, 0x02C9C8u, rd16(O(obj, 4)), obj);
}

static void thrower_wait(uint16_t obj);

/* $02C9D0. Set up, $62 of health. */
void ThrowerStart(uint16_t obj)
{
    wr16(O(obj, 0x24), 0x62);
    ThrowerInit(obj);
    wr16(O(obj, 0x48), 0);
    thrower_wait(obj);
}

/* loc_2C9DE. Waiting (state 2, pose 4). */
static void thrower_wait(uint16_t obj)
{
    wr16(O(obj, 4), 2);
    wr16(O(obj, 0x5C), 4);
    ThrowerWait(obj);
}

/* $02C9EA. State 2, then rising (pose 8) $29 frames. */
void ThrowerWait(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x48), 0x28);
    wr16(O(obj, 0x5C), 8);
}

/* $02CA02. State 4, then throwing (pose $C) $181 frames. */
void ThrowerRise(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) >= 0) return;
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x48), 0x180);
    wr16(O(obj, 0x5C), 0xC);
}

/* $02CA1A. State 6, a mine thrown every $20 frames from 16 above it, then waiting $120. */
void ThrowerThrow(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) < 0) {
        wr16(O(obj, 0x48), 0x120);
        thrower_wait(obj);
        return;
    }
    if (rd16(O(obj, 0x48)) & 0x1F) return;
    SpawnMineThrown(obj, 0, (uint16_t)-16);
}

/* ---- the troopers' shared pieces (enemies_troopers.c) ---- */

/* $02CA40. The trooper's look and boxes. */
void TrooperInit(uint16_t obj)
{
    wr16(O(obj, 2), 0xEF00);
    wr16(O(obj, 0xE), (uint16_t)(rd16(v_artTiles + 4) | rd16(v_shotPriority)));
    wr8(O(obj, 0x20), 0x48);
    wr8(O(obj, 0x21), 0xC0);
    wr8(O(obj, 0x23), 8);
    wr16(O(obj, 0x26), 0xF);
    wr32(O(obj, 0x2C), 0xF010F808);
    wr32(O(obj, 0x28), 0xE420F010);
}

/* loc_2CA7C. The trooper's pose's art. */
void TrooperArt(uint16_t obj)
{
    pose_art(obj, TROOPER_ARTS);
}

/* $02CAB8. $30000 the way it faces. */
void TrooperRun(uint16_t obj)
{
    if (!bit8(O(obj, 0xE), 3)) {
        wr32(O(obj, 0x18), 0x30000);
        return;
    }
    wr32(O(obj, 0x18), 0xFFFD0000);
}

/* $02CAD4. Slowing, $4000 a frame toward 0. */
void TrooperSlow(uint16_t obj)
{
    int32_t v = (int32_t)rd32(O(obj, 0x18));
    if (!v) return;
    if (v > 0) {
        if ((int32_t)((uint32_t)v - 0x4000) >= 0) {
            wr32(O(obj, 0x18), (uint32_t)v - 0x4000);
            return;
        }
    } else if ((int32_t)((uint32_t)v - 0xFFFFC000u) < 0) {
        wr32(O(obj, 0x18), (uint32_t)v + 0x4000);
        return;
    }
    wr32(O(obj, 0x18), 0);
}

/* $02CB0A. Aimed at the player, one of 8 poses by the angle (bit 0 of its art, flipped), and the
 * gun's place from the object (the table at $2CB76), the angle. */
uint16_t TrooperAim(uint16_t obj, uint16_t *dx, uint16_t *dy)
{
    uint32_t d1, a0;
    uint16_t angle = AngleToPlayer(obj, &d1, &a0);
    uint16_t i = (uint16_t)((uint16_t)(angle + 0x20) >> 4) & 0x1C;
    uint32_t art = rom32(0x02CB56u + i);
    clr8(O(obj, 0xE), 3);
    if (art & 1) {
        art &= ~1u;
        set8(O(obj, 0xE), 3);
    }
    wr32(O(obj, 8), art);
    wr16(O(obj, 0xC), 0);
    i >>= 1;
    *dx = (uint16_t)(int8_t)rom8(0x02CB76u + i);
    *dy = (uint16_t)(int8_t)rom8(0x02CB77u + i);
    return angle;
}

/* ---- the walking enemies' shared moves ---- */

/* $02CF18. Facing the player (+$E bit 3, left), PlayerDistance's d0. */
uint16_t FacePlayer(uint16_t obj)
{
    /* by instruction, jsr abs.l 20, tst.w d1, bpl.s, bset/bclr #,d16 20, rts (the fit was 20 on
     * entry, 50 on leaving) */
    uint16_t dx, dy;
    uint32_t one;
    cpu_charge_insn(20);
    uint16_t d = PlayerDistance(obj, &dx, &dy, &one);
    cpu_charge_insn(4 + ((int16_t)dx < 0 ? 8 : 10) + 20 + 16);
    if ((int16_t)dx < 0) {
        set8(O(obj, 0xE), 3);
        return d;
    }
    clr8(O(obj, 0xE), 3);
    return d;
}

/* $02CF32. The speed across the way it faces (negated when facing right). */
void SpeedFacing(uint16_t obj)
{
    cpu_charge_insn(16 + (bit8(O(obj, 0xE), 3) ? 10 : 8 + 24) + 16);   /* by instruction, btst #,d16, bne.s, neg.l d16 24, rts (the fit was 64) */
    if (!bit8(O(obj, 0xE), 3)) wr32(O(obj, 0x18), 0 - rd32(O(obj, 0x18)));
}

/* $02CF40. Falling, $6000 a frame, up to $7C000. 1 (N) while it still rises. */
int FallGravity(uint16_t obj)
{
    /* by instruction, tst.l d16 16, bmi.s, cmpi.l #,d16 24, bmi.s, move.l #,d16 24 or addi.l
     * #,d16 32, rts (the fit was 98) */
    int32_t v = (int32_t)rd32(O(obj, 0x1C));
    if (v >= 0 && (int32_t)((uint32_t)v - 0x7C000) >= 0) {
        cpu_charge_insn(16 + 8 + 24 + 8 + 24 + 16);
        wr32(O(obj, 0x1C), 0x7C000);
        return 0;
    }
    cpu_charge_insn(16 + (v < 0 ? 10 : 8 + 24 + 10) + 32 + 16);
    v = (int32_t)((uint32_t)v + 0x6000);
    wr32(O(obj, 0x1C), (uint32_t)v);
    return v < 0;
}

/* $02CF64. The walls, then the ground. */
void TerrainSidesDown(uint16_t obj)
{
    cpu_charge_insn(20);   /* by instruction, jsr abs.l, then jmp abs.l 12 (the fit was 20 on entry, 12 on leaving) */
    TerrainSides(obj);
    cpu_charge_insn(12);
    TerrainDown(obj);
}
