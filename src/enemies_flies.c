/* The flies, the one that circles the player (type $2A0), the ones a launcher (type $2AC) sends
 * round in loops (type $2A8), the one that dives at the player's height (type $2F4), their
 * end ($2A4), and the unused chain of type $2FC. Alien Soldier's instructions, routine by
 * routine. */
#include "game.h"

#define SINE_TABLE 0x01B514u   /* words, $200 bytes a turn, x's from +0, y's from -$80 */
#define FLY_TILES  0x827Au     /* word, the flies' tile word (v_artTiles + $C) */

/* lea table(pc,d0.w),a0, adda.w (a0),a0, jmp (a0) */
static void jump_rel(uint32_t table, uint16_t index, uint16_t obj)
{
    uint32_t at = table + (uint32_t)(int32_t)(int16_t)index;
    call_object(at + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}

/* loc_2A5B6 (another part's range, reached by jmp from here and elsewhere), the object a puff
 * ($E95DC, sub_2A7BC), sound $BB, and up to 4 pieces ($E95A4, sub_2A7BE) thrown out diagonally
 * from it (the table at $2A604). */
void PuffBurst(uint16_t obj)
{
    wr32(O(obj, 8), 0xE95DC);
    Spark160Self(obj);
    QueueSoundUnless2(0xBB);
    uint32_t speeds = 0x02A604u;
    for (int n = 3; n >= 0; n--) {
        uint16_t slot, type;
        if (!FreeSlot28(&slot, &type)) return;
        wr32(O(slot, 8), 0xE95A4);
        wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
        wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
        wr16(O(slot, 0x18), rom16(speeds));
        wr16(O(slot, 0x1C), rom16(speeds + 2));
        speeds += 4;
        Spark160(slot);
    }
}

/* $02D27C. A fly's look and boxes, +$27, +$25 and +$5A (times 16) from the table at $2D2CA by
 * `kind`. */
void FlyInit(uint16_t obj, uint16_t kind)
{
    wr16(O(obj, 2), 0xED00);
    wr16(O(obj, 0xE), (uint16_t)(rd16(FLY_TILES) | rd16(v_shotPriority)));
    wr8(O(obj, 0x20), 0x48);
    wr8(O(obj, 0x21), 0xC0);
    wr32(O(obj, 0x2C), 0xFF01FF01);
    wr32(O(obj, 0x28), 0xF808F808);
    uint32_t t = 0x02D2CAu + (uint32_t)(int32_t)(int16_t)kind;
    wr8(O(obj, 0x27), rom8(t));
    wr8(O(obj, 0x25), rom8(t + 1));
    wr16(O(obj, 0x5A), (uint16_t)(rom8(t + 2) << 4));
}

/* loc_2D2D2. The pose +$5C's art (only 4, the table at $2D2EC). */
static void fly_art(uint16_t obj)
{
    uint16_t pose = rd16(O(obj, 0x5C));
    if (!pose) return;
    wr16(O(obj, 2), 0xED00);
    wr32(O(obj, 8), rom32(0x02D2ECu + (uint32_t)(int32_t)(int16_t)(uint16_t)(pose - 4)));
    wr16(O(obj, 0xC), 0);
}

/* fly_art's time by its instructions, the rts in (move.w d16 12, beq.s, move.w #,d16 16,
 * subq.w, move.l (d8,pc,Xn),d16 30, clr.w d16 16) */
static uint32_t fly_art_cycles(uint16_t obj)
{
    return rd16(O(obj, 0x5C)) ? 12 + 8 + 16 + 4 + 30 + 16 + 16 : 12 + 10 + 16;
}

/* $02D2F0. The art and the flips of the heading +$4C (16 headings, the tables at $2D326 and
 * $2D366). */
void FlyHeading(uint16_t obj)
{
    /* charged by instruction (lsr.w #3 12, move.l (d8,pc,Xn),d16 30, or.w (d8,pc,Xn) 14), the
     * fit was 186 */
    cpu_charge_insn(12 + 8 + 8 + 12 + 30 + 16 + 8 + 12 + 8 + 12 + 14 + 12 + 16 + 16);
    uint16_t i = (uint16_t)((uint16_t)(rd16(O(obj, 0x4C)) + 0x10) & 0x1E0) >> 3;
    wr32(O(obj, 8), rom32(0x02D326u + i));
    wr16(O(obj, 0xC), 0);
    i >>= 1;
    uint16_t look = (uint16_t)((rd16(FLY_TILES) & 0xF7FF) | rd16(v_shotPriority) | rom16(0x02D366u + i));
    wr16(O(obj, 0xE), look);
    wr16(O(obj, 2), 0xCD00);
}

/* $02D386. Its speed along the heading (the sine times rx across, ry down), every $80 frames (by
 * its slot) a shot at the player (sub_2B206) when it is $20 or more away. */
void FlyMove(uint16_t obj, uint16_t rx, uint16_t ry)
{
    /* charged by instruction (lea abs.l 12, move.w (d8,a1,Xn) 14, muls.w by d2 and d3, move.l
     * d0,d16 16, jsr abs.l 20), paid before each call, the fit was 230 */
    reg_d2 = (reg_d2 & 0xFFFF0000u) | rx;   /* rx is d2.w (the callers' move.w) */
    cpu_charge_insn(12 + 8 + 12 + 14 + 14 + muls_cycles(rx) + muls_cycles(ry) + 16 + 16 + 12 + 4 + 8);
    uint16_t a = rd16(O(obj, 0x4C)) & 0x1FE;
    int16_t sy = (int16_t)rom16(SINE_TABLE - 0x80 + a);
    int16_t sx = (int16_t)rom16(SINE_TABLE + a);
    wr32(O(obj, 0x18), (uint32_t)(sx * (int16_t)rx));
    wr32(O(obj, 0x1C), (uint32_t)(sy * (int16_t)ry));
    if ((uint16_t)(rd16(v_gameFrames) + obj) & 0x7F) { cpu_charge_insn(10 + 16); return; }
    uint16_t dx, dy;
    uint32_t one;
    cpu_charge_insn(8 + 20);
    if (PlayerDistance(obj, &dx, &dy, &one) < 0x20) { cpu_charge_insn(8 + 10 + 16); return; }
    uint16_t slot, type;
    cpu_charge_insn(8 + 8 + 20);
    if (!FreeSlot28(&slot, &type)) { cpu_charge_insn(10 + 16); return; }
    wr16(O(obj, 0x56), slot);
    uint32_t d1, a0;
    cpu_charge_insn(8 + 12 + 20);
    uint16_t angle = AngleToPlayer(obj, &d1, &a0);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0x8004;
    cpu_charge_insn(4 + 4 + 4 + 8 + 12 + 20);
    AimedShotDefault(rd16(O(obj, 0x56)), obj, 0, 0, 0x8004, angle);
    cpu_charge_insn(16);
}

/* loc_2D61C. Shot down (or the spawns stopped), type $2A4, harmless, still. */
static void fly_hit(uint16_t obj)
{
    wr16(O(obj, 4), 0);
    wr16(obj, 0x2A4);
    wr16(O(obj, 0x48), 0x40);
    wr16(O(obj, 0x24), 0);
    wr8(O(obj, 0x21), 0);
    wr8(O(obj, 0x22), 0);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
}

/* the flies' first test after their first frame, shot to nothing, touched, or the spawns
 * stopped, 1 */
static int fly_done(uint16_t obj)
{
    if ((int16_t)rd16(O(obj, 0x24)) < 0) return 1;
    int hit = bit8(O(obj, 0x22), 7);
    clr8(O(obj, 0x22), 7);
    if (hit) return 1;
    return (int16_t)rd16(v_spawnDelay) >= 0;
}

/* ---- the circling fly (type $2A0) ---- */

/* $02D3E8. Type $2A0, its end (fly_hit), or its state (the table at $2D428) and its art. */
void FlyCircler(uint16_t obj)
{
    /* charged by instruction (tst.w d16 12, bclr #7,d16 20, tst.w abs.w 12, jsr abs.l 20, clr.w
     * d16 16, fly_hit 156 to its rts), paid before each call, the fit was 122 on entry, 84 on
     * leaving */
    uint32_t c = 12;
    if (rd16(O(obj, 4))) {
        c += 8 + 12;
        if ((int16_t)rd16(O(obj, 0x24)) < 0) { cpu_charge_insn(c + 10 + 156); fly_hit(obj); return; }
        c += 12 + 20;
        int hit = bit8(O(obj, 0x22), 7);
        if (hit || (int16_t)rd16(v_spawnDelay) >= 0) {
            cpu_charge_insn(c + (hit ? 10 : 12 + 12 + 10) + 156);
            fly_done(obj);
            fly_hit(obj);
            return;
        }
        cpu_charge_insn(c + 12 + 12 + 12 + 20);
        Random();
        wr16(O(obj, 6), 0);
        c = 16;
    } else c += 10;
    cpu_charge_insn(c + 18);
    FlyCirclerState(obj);
    cpu_charge_insn(10 + fly_art_cycles(obj));
    fly_art(obj);
}

/* $02D418. No new pose, the state (the table at $2D428). */
void FlyCirclerState(uint16_t obj)
{
    cpu_charge_insn(16 + 12 + 12 + 12 + 8);   /* by instruction, to the jmp (the fit was 60) */
    wr16(O(obj, 0x5C), 0);
    jump_rel(0x02D428u, rd16(O(obj, 4)), obj);
}

static uint32_t fly_drift(uint16_t obj);

/* $02D432. Set up, its home here, a random speed. */
void FlyCirclerStart(uint16_t obj)
{
    FlyInit(obj, 0);
    wr16(O(obj, 0x5C), 4);
    FlyHome(obj);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    FlyCirclerWait(obj);
}

/* $02D446. Hovering about its home until the player comes within $60, then circling (heading
 * $180, turning $10 a frame, $101 frames). */
void FlyCirclerWait(uint16_t obj)
{
    /* charged by instruction (jsr abs.l 20, cmpi.w, bcs.s, bra.w, the four move.w #,d16(a5) 16,
     * addq.w 16, rts), paid before the call, the fit was 370 on entry, 20 on leaving */
    uint16_t dx, dy;
    uint32_t one;
    cpu_charge_insn(20);
    if (PlayerDistance(obj, &dx, &dy, &one) >= 0x60) { cpu_charge_insn(8 + 8 + 10 + fly_drift(obj)); return; }
    cpu_charge_insn(8 + 10 + 4 * 16 + 16 + 16);
    wr16(O(obj, 0x4C), 0x180);
    wr16(O(obj, 0x4A), 0x10);
    wr16(O(obj, 0x48), 0x10);
    wr16(O(obj, 0x50), 0x100);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02D474. Its home (+$52 in the stage, +$54) its place, a random speed (the sine times 8). */
void FlyHome(uint16_t obj)
{
    wr16(O(obj, 0x52), rd16(O(obj, 0x10)));
    wr16(O(obj, 0x52), (uint16_t)(rd16(O(obj, 0x52)) + rd16(v_camX)));
    wr16(O(obj, 0x54), rd16(O(obj, 0x14)));
    uint16_t a = (uint16_t)((rd16(v_random) & 0xFF) * 2);
    uint32_t vy = (uint32_t)(int32_t)(int16_t)rom16(SINE_TABLE - 0x80 + a);
    uint32_t vx = (uint32_t)(int32_t)(int16_t)rom16(SINE_TABLE + a);
    wr32(O(obj, 0x18), vx << 3);
    wr32(O(obj, 0x1C), vy << 3);
}

/* the speed $4000 a frame toward the target, within -$20000..$20000, returns the 68000's cycles
 * from beq.s on (subi.l/addi.l #,d16(a5) 32, cmpi.l #,d16(a5) 24, move.l #,d16(a5) 24), to the
 * next part (`last`, to the rts, 16, with no bra.s) */
static uint32_t drift_toward(uint16_t obj, uint16_t off, int16_t d, int last)
{
    if (!d) return 10 + (last ? 16 : 0);
    uint32_t c = 8 + 4;
    if (d < 0) {
        wr32(O(obj, off), rd32(O(obj, off)) - 0x4000);
        c += 8 + 32 + 24;
        if ((int32_t)rd32(O(obj, off)) < (int32_t)0xFFFE0000) {
            wr32(O(obj, off), 0xFFFE0000);
            return c + 8 + 24 + (last ? 16 : 10);
        }
        return c + 10 + (last ? 16 : 0);
    }
    wr32(O(obj, off), rd32(O(obj, off)) + 0x4000);
    c += 10 + 32 + 24;
    if ((int32_t)rd32(O(obj, off)) > 0x20000) { wr32(O(obj, off), 0x20000); return c + 8 + 24 + (last ? 16 : 0); }
    return c + 10 + (last ? 16 : 0);
}

/* loc_2D4B2. Drifting about its home (up to $20 off either way, by the random number). */
static uint32_t fly_drift(uint16_t obj)
{
    /* returns its 68000 cycles, each part's move.w d16(a5) 12, move.b abs.w 12, andi.w, subi.w,
     * add.w, (move.w d16(a5) 12, add.w abs.w 12, sub.w, or sub.w d16(a5) 12), then the speed's */
    uint16_t d = (uint16_t)(rd16(O(obj, 0x52)) + (uint16_t)((rd8(v_random) & 0x3F) - 0x20));
    d = (uint16_t)(d - (uint16_t)(rd16(O(obj, 0x10)) + rd16(v_camX)));
    uint32_t c = 12 + 12 + 8 + 8 + 4 + 12 + 12 + 4 + drift_toward(obj, 0x18, (int16_t)d, 0);
    d = (uint16_t)(rd16(O(obj, 0x54)) + (uint16_t)((rd8(v_random + 1) & 0x3F) - 0x20));
    d = (uint16_t)(d - rd16(O(obj, 0x14)));
    return c + 12 + 12 + 8 + 8 + 4 + 12 + drift_toward(obj, 0x1C, (int16_t)d, 1);
}

/* $02D55E. Circling, turning +$4A a frame, every $11 frames three times a random wait and a turn
 * toward the player, then $10 again. Its time out or below y $140, its last loop (heading
 * rounded to $10). */
void FlyCirclerCircle(uint16_t obj)
{
    /* charged by instruction (add.w d0,d16 16, andi.w #,d16 20, bsr.w 18, subq.w/addq.w d16 16,
     * cmpi.w #,d16 16), paid before each call, the fit was 68 on entry, 126 on leaving */
    uint32_t c;
    cpu_charge_insn(12 + 16 + 20 + 18);
    wr16(O(obj, 0x4C), (uint16_t)(rd16(O(obj, 0x4C)) + rd16(O(obj, 0x4A))));
    wr16(O(obj, 0x4C), rd16(O(obj, 0x4C)) & 0x1FF);
    FlyHeading(obj);
    cpu_charge_insn(8 + 8 + 18);
    FlyMove(obj, 0x10, 0x10);
    c = 16;
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if ((int16_t)rd16(O(obj, 0x48)) < 0) {
        c += 8 + 16 + 12 + 8;
        wr16(O(obj, 0x4E), (uint16_t)(rd16(O(obj, 0x4E)) + 1));
        if (!(rd16(O(obj, 0x4E)) & 3)) {
            c += 8 + 16 + 16 + 10;
            wr16(O(obj, 0x4A), 0x10);
            wr16(O(obj, 0x48), 0x10);
        } else {
            cpu_charge_insn(c + 10 + 12 + 8 + 12 + 20);
            wr16(O(obj, 0x48), rd8(v_random) & 0x1F);
            uint32_t d1, a0;
            uint16_t angle = AngleToPlayer(obj, &d1, &a0);
            c = 12 + 4 + 8 + 8;
            if (((uint16_t)(rd16(O(obj, 0x4C)) - angle) & 0x1FF) >= 0x100) { c += 8 + 16 + 10; wr16(O(obj, 0x4A), 8); }
            else { c += 10 + 16; wr16(O(obj, 0x4A), 0xFFF8); }
        }
    } else c += 10;
    c += 16;
    wr16(O(obj, 0x50), (uint16_t)(rd16(O(obj, 0x50)) - 1));
    if (rd16(O(obj, 0x50))) {
        c += 8 + 16;
        if (rd16(O(obj, 0x14)) < 0x140) { cpu_charge_insn(c + 8 + 16); return; }
    }
    cpu_charge_insn(c + 10 + 16 + 20 + 16 + 16);
    wr16(O(obj, 2), 0xCF00);
    wr16(O(obj, 0x4C), rd16(O(obj, 0x4C)) & 0x1F0);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02D5F0. The last loop, $10 a frame, to heading $1C0 (then it flies on). */
void FlyCirclerLeave(uint16_t obj)
{
    wr16(O(obj, 0x4C), (uint16_t)(rd16(O(obj, 0x4C)) + 0x10));
    wr16(O(obj, 0x4C), rd16(O(obj, 0x4C)) & 0x1FF);
    FlyHeading(obj);
    FlyMove(obj, 0x10, 0x10);
    if (rd16(O(obj, 0x4C)) == 0x1C0) wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02D640. Type $2A4, a shot at the player (sub_2B4BE) unless on the easiest setting, then the
 * puff and its pieces. */
void FlyEnd(uint16_t obj)
{
    if (rd16(v_difficulty)) {
        uint16_t slot, type;
        if (FreeSlot28(&slot, &type)) {
            wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
            wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
            reg_d2 = (reg_d2 & 0xFFFF0000u) | 0x8004;
            DescribedShot0(slot, 0x8004, 0);   /* (d6 unused, the description at $2B526 aims at the player) */
        }
    }
    PuffBurst(obj);
}

/* ---- the looping fly (type $2A8) ---- */

/* $02D66C. Type $2A8, its end, or its state (the table at $2D6AC) and its art. */
void FlyLooper(uint16_t obj)
{
    /* charged by instruction as FlyCircler (the fit was 122 on entry, 84 on leaving) */
    uint32_t c = 12;
    if (rd16(O(obj, 4))) {
        c += 8 + 12;
        if ((int16_t)rd16(O(obj, 0x24)) < 0) { cpu_charge_insn(c + 10 + 156); fly_hit(obj); return; }
        c += 12 + 20;
        int hit = bit8(O(obj, 0x22), 7);
        if (hit || (int16_t)rd16(v_spawnDelay) >= 0) {
            cpu_charge_insn(c + (hit ? 10 : 12 + 12 + 10) + 156);
            fly_done(obj);
            fly_hit(obj);
            return;
        }
        cpu_charge_insn(c + 12 + 12 + 12 + 20);
        Random();
        wr16(O(obj, 6), 0);
        c = 16;
    } else c += 10;
    cpu_charge_insn(c + 18);
    FlyLooperState(obj);
    cpu_charge_insn(10 + fly_art_cycles(obj));
    fly_art(obj);
}

/* $02D69C. No new pose, the state (the table at $2D6AC). */
void FlyLooperState(uint16_t obj)
{
    wr16(O(obj, 0x5C), 0);
    jump_rel(0x02D6ACu, rd16(O(obj, 4)), obj);
}

/* $02D6B2. Set up, heading $180, turning to $80, 8 a frame (+$58 set, -8). */
void FlyLooperStart(uint16_t obj)
{
    FlyInit(obj, 0);
    wr16(O(obj, 0x5C), 4);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x50), 0x10);
    wr16(O(obj, 0x4C), 0x180);
    wr16(O(obj, 0x4E), 0x80);
    if (rd16(O(obj, 0x58))) wr16(O(obj, 0x4A), 0xFFF8);
    else wr16(O(obj, 0x4A), 8);
    FlyLooperLoop(obj);
}

/* $02D6E8. Turning +$4A a frame at speed +$50, at the heading +$4E, the next leg's turn, heading
 * and speed (the tables at $2D758 or, with +$58, $2D76A), after the fourth, it flies on. */
void FlyLooperLoop(uint16_t obj)
{
    wr16(O(obj, 0x4C), (uint16_t)(rd16(O(obj, 0x4C)) + rd16(O(obj, 0x4A))));
    wr16(O(obj, 0x4C), rd16(O(obj, 0x4C)) & 0x1FF);
    FlyHeading(obj);
    FlyMove(obj, rd16(O(obj, 0x50)), rd16(O(obj, 0x50)));
    if (rd16(O(obj, 0x4E)) != rd16(O(obj, 0x4C))) return;
    uint32_t i = (uint32_t)(int32_t)(int16_t)rd16(O(obj, 0x48));
    if (!rd16(O(obj, 0x58))) {
        wr16(O(obj, 0x4A), rom16(0x02D758u + i));
        wr16(O(obj, 0x4E), rom16(0x02D75Eu + i));
        wr16(O(obj, 0x50), rom16(0x02D764u + i));
    } else {
        wr16(O(obj, 0x4A), rom16(0x02D76Au + i));
        wr16(O(obj, 0x4E), rom16(0x02D770u + i));
        wr16(O(obj, 0x50), rom16(0x02D776u + i));
    }
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) + 2));
    if (rd16(O(obj, 0x48)) != 8) return;
    wr16(O(obj, 2), 0xCF00);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* ---- the diving fly (type $2F4) ---- */

/* loc_2D8CC. Shot down, harmless, still, the puff and its pieces. */
static void diver_hit(uint16_t obj)
{
    wr16(O(obj, 0x24), 0);
    wr8(O(obj, 0x21), 0);
    wr8(O(obj, 0x22), 0);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    PuffBurst(obj);
}

/* $02D77E. Type $2F4, its end, or its state (the table at $2D7BE) and its art. */
void FlyDiver(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 122 on entry, 84 on leaving,
     * the hit's code, loc_2D8CC, not timed) */
    uint32_t c = 12;
    if (rd16(O(obj, 4))) {
        c += 8 + 12;
        if ((int16_t)rd16(O(obj, 0x24)) < 0) { cpu_charge_insn(c + 10); fly_done(obj); diver_hit(obj); return; }
        c += 12 + 20;
        if (bit8(O(obj, 0x22), 7)) { cpu_charge_insn(c + 10); fly_done(obj); diver_hit(obj); return; }
        c += 12 + 12;
        if ((int16_t)rd16(v_spawnDelay) >= 0) { cpu_charge_insn(c + 10); fly_done(obj); diver_hit(obj); return; }
        fly_done(obj);
        cpu_charge_insn(c + 12 + 20);
        Random();
        wr16(O(obj, 6), 0);
        c = 16;
    } else c += 10;
    cpu_charge_insn(c + 18);
    FlyDiverState(obj);
    cpu_charge_insn(10 + fly_art_cycles(obj));
    fly_art(obj);
}

/* $02D7AE. No new pose, the state (the table at $2D7BE). */
void FlyDiverState(uint16_t obj)
{
    wr16(O(obj, 0x5C), 0);
    jump_rel(0x02D7BEu, rd16(O(obj, 4)), obj);
}

/* $02D7C8. Set up, heading down ($80), falling 2 a frame, it will turn away from the player. */
void FlyDiverStart(uint16_t obj)
{
    FlyInit(obj, 0);
    wr8(O(obj, 0x25), 2);
    wr16(O(obj, 0x4C), 0x80);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    FlyHeading(obj);
    wr16(O(obj, 0x1C), 2);
    if ((int16_t)(rd16(v_playerX) - rd16(O(obj, 0x10))) < 0) {
        wr16(O(obj, 0x4E), 8);
        return;
    }
    wr16(O(obj, 0x4E), 0xFFF8);
}

/* $02D802. Falling until $20 or more below the player's centre. */
void FlyDiverFall(uint16_t obj)
{
    uint16_t d = (uint16_t)(rd16(O(obj, 0x14)) - rd16(v_playerY));
    if ((int16_t)d < 0) return;
    if (d < 0x20) return;
    wr16(O(obj, 0x50), 0);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02D834. Stopped, $10 frames of turning. */
void FlyDiverStop(uint16_t obj)
{
    wr16(O(obj, 0x1C), 0);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x48), 0x10);
}

/* $02D844. Turning +$4E a frame, then flying off sideways (3 a frame, away from the turn) for
 * $1C0 frames. */
void FlyDiverTurn(uint16_t obj)
{
    wr16(O(obj, 0x4C), (uint16_t)(rd16(O(obj, 0x4C)) + rd16(O(obj, 0x4E))));
    FlyHeading(obj);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 0x48), 0x1C0);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
    wr16(O(obj, 0x18), 3);
    if (!bit8(O(obj, 0x4E), 7)) wr16(O(obj, 0x18), (uint16_t)-(int16_t)rd16(O(obj, 0x18)));
}

/* $02D874. Flying off, following the player's height, gone after its time. */
void FlyDiverAway(uint16_t obj)
{
    FlyDiverFollow(obj);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (!rd16(O(obj, 0x48))) set8(O(obj, 2), 4);
}

/* $02D886. Its speed down $2000 a frame toward the player's centre, within -$20000..$20000. */
void FlyDiverFollow(uint16_t obj)
{
    uint16_t d = (uint16_t)(rd16(v_playerY) - rd16(O(obj, 0x14)));
    if (!d) return;
    if ((int16_t)d < 0) {
        wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) - 0x2000);
        if ((int32_t)rd32(O(obj, 0x1C)) <= (int32_t)0xFFFE0000) wr32(O(obj, 0x1C), 0xFFFE0000);
        return;
    }
    wr32(O(obj, 0x1C), rd32(O(obj, 0x1C)) + 0x2000);
    if ((int32_t)rd32(O(obj, 0x1C)) >= 0x20000) wr32(O(obj, 0x1C), 0x20000);
}

/* ---- the flies' launcher (type $2AC) ---- */

/* $02D8E8. Type $2AC, by +4 (the table at $2D8F4). */
void FlyLauncher(uint16_t obj)
{
    jump_rel(0x02D8F4u, rd16(O(obj, 4)), obj);
}

/* $02D8FC. At ($120, $90), hidden, $20 frames. */
void FlyLauncherStart(uint16_t obj)
{
    wr16(O(obj, 0x10), 0x120);
    wr16(O(obj, 0x14), 0x90);
    wr16(O(obj, 2), 0xD00);
    wr16(O(obj, 0x48), 0x20);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02D91A. The wait. */
void FlyLauncherWait(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 0x4A), 0);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02D92A. Eight slots kept (type $10) and listed at +$4C, one a frame. */
void FlyLauncherKeep(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot, 0x10);
    wr16(O(obj, 0x4C + rd16(O(obj, 0x48))), slot);
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) + 2));
    if (rd16(O(obj, 0x48)) == 0x10) wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02D954. Every $10 frames a looping fly (type $2A8) from the list, $100 right of it the first
 * time round, $80 left the second (+$58 the round), then gone. */
void FlyLauncherSend(uint16_t obj)
{
    if (rd16(v_gameFrames) & 0xF) return;
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 2));
    if ((int16_t)rd16(O(obj, 0x48)) < 0) {
        if (rd16(O(obj, 0x4A))) {
            set8(O(obj, 2), 4);
            return;
        }
        wr16(O(obj, 0x4A), (uint16_t)(rd16(O(obj, 0x4A)) + 1));
        wr16(O(obj, 4), 4);
        wr16(O(obj, 0x48), 0);
        return;
    }
    uint16_t slot = rd16(O(obj, 0x4C + rd16(O(obj, 0x48))));
    wr16(slot, 0x2A8);
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr16(O(slot, 0x58), rd16(O(obj, 0x4A)));
    if (!rd16(O(obj, 0x4A))) {
        wr16(O(slot, 0x10), (uint16_t)(rd16(O(slot, 0x10)) + 0x100));
        return;
    }
    wr16(O(slot, 0x10), (uint16_t)(rd16(O(slot, 0x10)) - 0x80));
}

/* $02D9BA. A diving fly (type $2F4) in the slot at (x, $80). */
void SpawnFlyDiver(uint16_t slot, uint16_t x)
{
    wr16(slot, 0x2F4);
    wr16(O(slot, 2), 0xD80);
    wr16(O(slot, 0x14), 0x80);
    wr16(O(slot, 0x10), x);
}

/* $02D9D0. Type $2FC (no record reaches it), by +4 (the table at $2D9DC). */
void FlyChain(uint16_t obj)
{
    jump_rel(0x02D9DCu, rd16(O(obj, 4)), obj);
}

/* $02D9E0. A diving fly at its place (its +$4A and +$5E passed on, +$50 $10), kept at +$4A,
 * $10 frames. */
void FlyChainSend(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot, 0x2F4);
    wr16(O(slot, 0x10), rd16(O(obj, 0x10)));
    wr16(O(slot, 0x14), rd16(O(obj, 0x14)));
    wr16(O(slot, 0x4A), rd16(O(obj, 0x4A)));
    wr16(O(slot, 0x5E), rd16(O(obj, 0x5E)));
    wr16(O(slot, 0x50), 0x10);
    wr16(O(obj, 0x4A), slot);
    wr16(O(obj, 0x48), 0x10);
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) + 2));
}

/* $02DA1A. The wait, four in all, then gone. */
void FlyChainWait(uint16_t obj)
{
    wr16(O(obj, 0x48), (uint16_t)(rd16(O(obj, 0x48)) - 1));
    if (rd16(O(obj, 0x48))) return;
    wr16(O(obj, 0x5E), (uint16_t)(rd16(O(obj, 0x5E)) + 1));
    if (rd16(O(obj, 0x5E)) == 4) {
        set8(O(obj, 2), 4);
        return;
    }
    wr16(O(obj, 4), (uint16_t)(rd16(O(obj, 4)) - 2));
}
