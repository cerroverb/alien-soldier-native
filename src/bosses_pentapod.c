/* The five-limbed hovering boss of type $1C0 (the root at $C620) and its parts (type $1C4
 * once it comes apart), a tree of 25 parts built from a list (each placed round its parent by
 * a radius and an angle), posed from tables by +$4A, bobbing on a sine by +$4B (also its
 * timer) and attacking at random, a dash, a spin, a dive, a whirl, a wobble. Its +$56 is the
 * body's angle (a turn of $200), +6 and +$5A the angle it turns toward and an offset (a turn of
 * $100). No recorded run reached any of it (the scripted player never gets there), the whole
 * file is ported from the listing. The word at $C67C ($5C of the root) holds the parts' count
 * and $C67E their frame count. Also here, the helpers of $0427EC-$04287C it shares with the
 * objects of $0418FC-$042A10 (the angle to an object, the weighted random pick) and the clamp
 * of plane B's camera at $035614 it jumps to. */
#include "game.h"

#define SINE            0x01B514u   /* words, by the angle from +0, the other axis from -$80 */
#define PENTA_STATES    0x040D02u   /* the state table (each entry an offset from itself) */
#define PENTA_PARTS     0x041568u   /* the parts' list (PentapodBuildParts) */
#define PENTA_POSES     0x04165Cu   /* the poses by +$4A (PentapodPose) */
#define PENTA_WOBBLE    0x0411B0u   /* the wobble's eight turn steps (bytes) */
#define PENTA_CHUNKS_A  0x040DC4u   /* the chunk lists drawn by the frame count */
#define PENTA_CHUNKS_B  0x040DFAu
#define PENTA_FIRST     0x040DD6u   /* the chunks drawn at the start */
#define PENTA_BOXES     0x01BD78u   /* its parts' boxes (ObjectsBoxes) */
#define PICK_FAR        0x040EE0u   /* the attacks' weights and offsets, the player far and near */
#define PICK_NEAR       0x040EFAu
#define ANGLE_ARCS      0x042838u   /* the angle (a turn of $100) by the slope times 4, from 4 to 35 */
#define ANGLE_BASES     0x04285Cu   /* the octants' base angles (doubled) and mirror bits */
#define ROOT_PARTS      0xC67Cu     /* the root's +$5C, its parts */
#define ROOT_FRAMES     0xC67Eu     /* the root's +$5E, its frames */

static void pentapod_tail(uint16_t obj);

/* ---- the helpers of $0427EC-$04287C ---- */

/* $0427EC. The angle from the object a5 to the object a4, a turn of $100 in d0's byte, the
 * slope (the longer side times 4 over the shorter, at most 35) looked up in ANGLE_ARCS,
 * mirrored and offset by the octant's entry of ANGLE_BASES, then (the tail at $42864) bit 6
 * set. Straight above or below, $40 or $C0, level, $40 or $C0 by the side. */
uint8_t AngleByteTo(uint16_t obj, uint16_t target)
{
    uint32_t a0 = ANGLE_BASES;
    uint16_t d0 = (uint16_t)(rd16(target + 0x10) - rd16(obj + 0x10));
    if (!d0) {
        uint16_t d1 = (uint16_t)(rd16(target + 0x14) - rd16(obj + 0x14));
        return (uint8_t)((((d1 >> 8) & 0x80) + 0x40) | 0x40);
    }
    if ((int16_t)d0 < 0) {
        d0 = (uint16_t)-d0;
        a0 += 4;
    }
    uint16_t d1 = (uint16_t)(rd16(target + 0x14) - rd16(obj + 0x14));
    if (!d1) return (uint8_t)((rom8(a0) & 0x80) | 0x40);
    if ((int16_t)d1 < 0) {
        d1 = (uint16_t)-d1;
        a0 += 2;
    }
    if (d1 >= d0) {
        uint16_t t = d0;
        d0 = d1;
        d1 = t;
        a0 += 1;
    }
    uint32_t q = ((uint32_t)d0 << 2) / d1;        /* divu.w, past a word the dividend stays */
    uint16_t slope = q > 0xFFFF ? (uint16_t)(d0 << 2) : (uint16_t)q;
    if (slope >= 0x23) slope = 35;
    uint8_t arc = rom8(ANGLE_ARCS + slope);
    uint8_t base = rom8(a0);
    if (base & 0x80) arc = (uint8_t)-arc;
    arc = (uint8_t)(arc + (uint8_t)(base + base));
    return arc | 0x40;
}

/* $04286A. A random pick from a table of weights (a word each, an offset word after each)
 * the random word less each weight in turn until it runs out, the address of that entry's
 * offset. */
uint32_t WeightedPick(uint32_t table)
{
    uint16_t d0 = (uint16_t)Random();
    for (;;) {
        uint16_t w = rom16(table);
        table += 2;
        int carry = d0 < w;
        d0 = (uint16_t)(d0 - w);
        if (carry || !d0) return table;
        table += 2;
    }
}

/* loc_4287C, the pick, then the jump to the entry's offset from itself */
static void weighted_jump(uint32_t table, uint16_t obj)
{
    uint32_t at = WeightedPick(table);
    call_object(at + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}

/* $035614 (reached by jmp from PentapodCamera and $042570). Plane B's camera clamped, its x
 * at $80 or more, or under -$150, or its y under $E0 or at $1D0 or more (negative, under
 * -$30), sets its x to -$150. */
void CameraBClamp(void)
{
    int16_t bx = (int16_t)rd16(v_camBX);
    if (bx >= 0) {
        if (bx >= 0x80) goto clamp;
    } else if ((int16_t)(bx - (int16_t)0xFEB0) < 0) {
        goto clamp;
    }
    {
        int16_t by = (int16_t)rd16(v_camBY);
        if (by >= 0) {
            if ((int16_t)(by - 0xE0) < 0) goto clamp;
            if ((int16_t)(by - 0x1D0) >= 0) goto clamp;
            return;
        }
        if ((int16_t)(by - (int16_t)0xFFD0) < 0) goto clamp;
        return;
    }
clamp:
    wr16(v_camBX, 0xFEB0);
}

/* ---- the parts ---- */

/* $0417D8. The parts from the list a1 into the slots from a4 (the root a5's own first), a
 * long each, an art (bit 30, a table of 8 arts round the turn, to +$50, the top byte's bits
 * times 4 into the attribute, which starts as the root's), a radius word (+$4C, its low two
 * bits times 4 added to the bucket $C0) and an angle word (+$56), status $C000, type $10, the
 * parent's slot at +$4E (the part before, or the one a negative long with a payload set
 * aside, $80000000 takes it back, none left ends the list). The count to ROOT_PARTS and d7,
 * the root's +$4E 0. */
uint16_t PentapodBuildParts(uint32_t list, uint16_t slot, uint16_t root)
{
    uint16_t d7 = 0;
    uint16_t parent = root;
    uint16_t stack[16];
    int sp = 0;
    stack[sp++] = 0;
    uint16_t attr = rd16(root + 0xE);
    for (;;) {
        uint32_t d4 = rom32(list);
        list += 4;
        if ((int32_t)d4 < 0) {
            d4 &= 0x7FFFFFFFu;
            if (d4) {
                if (sp < 16) stack[sp++] = parent;
                continue;
            }
            parent = stack[--sp];
            if (!parent) break;
            continue;
        }
        wr16(slot + 0xE, attr);
        wr8(slot + 0x20, 0xC0);
        if (d4 & 0x40000000u) {
            wr32(slot + 0x50, d4 & ~0x40000000u);
        } else {
            wr32(slot + 8, d4);
            wr32(slot + 0x50, 0);
        }
        uint16_t top = (uint16_t)((d4 >> 16) & 0xFF00) << 2;
        wr16(slot + 0xE, rd16(slot + 0xE) | top);
        wr16(slot + 2, 0xC000);
        wr16(slot + 0x4C, rom16(list));
        list += 2;
        wr8(slot + 0x20, (uint8_t)(rd8(slot + 0x20) + ((rd8(slot + 0x4D) & 3) << 2)));
        wr16(slot + 0x56, rom16(list));
        list += 2;
        wr16(slot + 0x4E, parent);
        d7++;
        wr16(slot, 0x10);
        parent = slot;
        slot += 0x60;
    }
    wr16(ROOT_PARTS, d7);
    wr16(root + 0x4E, 0);
    return d7;
}

/* $04185E. The parts placed, each at its parent's place plus its radius along its angle
 * added up its parents' (y the sine's, x the other axis, negated, the root facing left (bit
 * 3 of its +$E) mirrors x and the part's attribute bit 11), a part with an art table takes
 * the art of ($F8 - the angle) / 8. */
void PentapodPlaceParts(uint16_t obj)
{
    uint16_t d7 = (uint16_t)(rd16(ROOT_PARTS) - 1);
    uint16_t part = obj + 0x60;
    int left = bit8(obj + 0xE, 3);
    for (;;) {
        wr16(part + 0xE, rd16(part + 0xE) & 0xF7FF);
        uint16_t angle = rd16(part + 0x56);
        uint16_t a0 = part;
        for (;;) {
            uint16_t up = rd16(a0 + 0x4E);
            if (!up) break;
            a0 = up;
            angle += rd16(a0 + 0x56);
        }
        uint32_t table = rd32(part + 0x50);
        if (table) {
            uint16_t at = (uint16_t)((uint16_t)(0xF8 - angle) >> 3) & 0x1C;
            wr32(part + 8, rom32(table + at));
        }
        uint16_t at = angle & 0x1FE;
        int16_t d0 = (int16_t)-(int16_t)rom16(SINE + at);
        int16_t d1 = (int16_t)rom16(SINE - 0x80 + at);
        int32_t dy = d0 * (int16_t)rd16(part + 0x4C);
        int32_t dx = d1 * (int16_t)rd16(part + 0x4C);
        if (left) {
            dx = -dx;
            wr16(part + 0xE, rd16(part + 0xE) ^ 0x800);
        }
        uint16_t parent = rd16(part + 0x4E);
        wr32(part + 0x10, (uint32_t)dx + rd32(parent + 0x10));
        wr32(part + 0x14, (uint32_t)dy + rd32(parent + 0x14));
        part += 0x60;
        if (d7-- == 0) break;
    }
}

/* $04150C. The pose by +$4A (its bit 0 aside), a list of runs (an offset from itself each,
 * 0 the end), each a count and that many + 1 angle words for the parts in turn (a negative
 * word leaves its part), the part's angle eases an eighth toward twice the byte. */
void PentapodPose(uint16_t obj)
{
    uint32_t a1 = PENTA_POSES + (rd8(obj + 0x4A) & 0xE);
    a1 += (uint32_t)(int32_t)(int16_t)rom16(a1);
    uint16_t part = obj + 0x60;
    for (;;) {
        uint16_t off = rom16(a1);
        a1 += 2;
        if (!off) return;
        uint32_t a0 = a1 - 2 + (uint32_t)(int32_t)(int16_t)off;
        uint16_t n = rom16(a0);
        a0 += 2;
        for (;;) {
            uint16_t e = rom16(a0);
            a0 += 2;
            if ((int16_t)e >= 0) {
                int16_t v = (int16_t)(int8_t)e;
                v = (int16_t)(v + v);
                v = (int16_t)(v - (int16_t)rd16(part + 0x56));
                v >>= 3;
                wr16(part + 0x56, (uint16_t)(rd16(part + 0x56) + (uint16_t)v));
            }
            part += 0x60;
            if (n-- == 0) break;
        }
    }
}

/* $041456. Type $1C4, a part come loose. Its +$4B counting (set, down to 0) ends it with a
 * big explosion, harmless. Else it turns by +$5C, its art from its table (+$50) by the angle
 * / 8. */
void PentapodPart(uint16_t obj)
{
    if (rd8(obj + 0x4B)) {
        wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
        if (!rd8(obj + 0x4B)) {
            BigExplosion(obj);
            wr8(obj + 0x21, 0);
            return;
        }
    }
    wr16(obj + 0x56, rd16(obj + 0x56) + rd16(obj + 0x5C));
    uint32_t table = rd32(obj + 0x50);
    if (!table) return;
    uint16_t at = (uint16_t)(rd16(obj + 0x56) >> 3) & 0x1C;
    wr32(obj + 8, rom32(table + at));
}

/* ---- the boss's helpers ---- */

/* $040F02. C when the boss has left the arena the way it moves, its stage x under $400
 * moving left (its x speed negative), or past $600 moving right. */
int PentapodEdge(uint16_t obj)
{
    uint16_t x = (uint16_t)(rd16(v_camX) + rd16(obj + 0x10));
    if ((int16_t)rd16(obj + 0x18) < 0) return x < 0x400;
    return 0x600 < x;
}

/* $040F1E. The five limbs' ends (parts 5, 10, 15, 20 and 24) harmless (bit 6 of +$21). */
void PentapodHarmless(uint16_t obj)
{
    wr8(obj + 0x201, rd8(obj + 0x201) & 0xBF);
    wr8(obj + 0x3E1, rd8(obj + 0x3E1) & 0xBF);
    wr8(obj + 0x5C1, rd8(obj + 0x5C1) & 0xBF);
    wr8(obj + 0x7A1, rd8(obj + 0x7A1) & 0xBF);
    wr8(obj + 0x921, rd8(obj + 0x921) & 0xBF);
}

/* $040F3E. The five limbs' ends hostile. */
void PentapodHostile(uint16_t obj)
{
    wr8(obj + 0x201, rd8(obj + 0x201) | 0x40);
    wr8(obj + 0x3E1, rd8(obj + 0x3E1) | 0x40);
    wr8(obj + 0x5C1, rd8(obj + 0x5C1) | 0x40);
    wr8(obj + 0x7A1, rd8(obj + 0x7A1) | 0x40);
    wr8(obj + 0x921, rd8(obj + 0x921) | 0x40);
}

/* $041226. The vector of the body's angle (+$56 / 2 less +$5A, a turn of $100) shifted left
 * by d2, d0 the sine negated (y), d1 the other axis (x, negated facing left). */
uint32_t PentapodVector(uint16_t obj, uint16_t shift, uint32_t *d1)
{
    uint16_t at = (uint16_t)(((int16_t)rd16(obj + 0x56) >> 1) - rd16(obj + 0x5A));
    at = (uint16_t)(at + at) & 0x1FE;
    int16_t d0 = (int16_t)-(int16_t)rom16(SINE + at);
    int16_t s1 = (int16_t)rom16(SINE - 0x80 + at);
    if (bit8(obj + 0xE, 3)) s1 = (int16_t)-s1;
    *d1 = (uint32_t)((int32_t)s1 << (shift & 63));
    return (uint32_t)((int32_t)d0 << (shift & 63));
}

/* $041260 (reached by no code), the boss faces the player (bit 11 set when the player is to
 * its left). */
void PentapodFacePlayer(uint16_t obj)
{
    uint16_t dx, dy;
    uint32_t one;
    PlayerDistance(obj, &dx, &dy, &one);
    if ((int16_t)dx < 0) wr16(obj + 0xE, rd16(obj + 0xE) | 0x800);
}

/* $041272. The boss aims at the player, facing right, or left (bit 11) when the angle to the
 * player (AngleByteTo) is negative, which is then negated, +$5A the offset d3, +6 the angle
 * plus it (its high byte d2's before, the routine before's, FlashColoursDefault's). */
void PentapodAim(uint16_t obj, uint16_t offset)
{
    wr16(obj + 0xE, rd16(obj + 0xE) & 0xF7FF);
    uint8_t angle = AngleByteTo(obj, PLAYER_OBJ);
    uint16_t d2 = (uint16_t)((reg_d2 & 0xFF00) | angle);
    if (angle & 0x80) {
        wr16(obj + 0xE, rd16(obj + 0xE) | 0x800);
        d2 = (uint16_t)((d2 & 0xFF00) | (uint8_t)-angle);
    }
    wr16(obj + 0x5A, offset);
    d2 = (uint16_t)(d2 + rd16(obj + 0x5A));
    wr16(obj + 6, d2);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
}

/* $0412A4. The body's angle +$56 turns a quarter of the way (in bytes) toward twice +6. */
void PentapodTurn(uint16_t obj)
{
    uint8_t half = (uint8_t)(rd16(obj + 0x56) >> 1);
    int8_t d0 = (int8_t)(uint8_t)(rd8(obj + 7) - half);
    d0 = (int8_t)(d0 >> 2);
    wr16(obj + 0x56, (uint16_t)(rd16(obj + 0x56) + (uint16_t)(int16_t)d0));
}

/* $0412BA. The y speed, a quarter of the way to y $100 plus the sine of +$4B times 4 (a
 * turn of $80 frames), times 64. */
void PentapodBobSpeed(uint16_t obj)
{
    uint16_t at = (uint16_t)(rd8(obj + 0x4B) << 2) & 0x1FE;
    int32_t goal = ((int32_t)(int16_t)rom16(SINE + at) << 6) + 0x1000000;
    goal -= (int32_t)rd32(obj + 0x14);
    wr32(obj + 0x1C, (uint32_t)(goal >> 2));
}

/* $041332. The chunk list of a table (a mask word, then offsets from themselves) at the
 * index d0 masked, drawn. */
void PentapodChunks(uint16_t index, uint32_t table)
{
    index &= rom16(table);
    table += 2;
    table += index;
    table += (uint32_t)(int32_t)(int16_t)rom16(table);
    DrawChunks(table);
}

/* $041492. A piece of debris (SpawnDebris, its effect) thrown back along the boss's speeds
 * from a random place within d1's two words (x, y) of it. */
void PentapodDebris(uint16_t obj, uint32_t range)
{
    uint32_t a0, a1;
    if (!SpawnDebris(&a0, &a1)) return;
    SpawnEffect((uint16_t)a0, a1);
    uint16_t slot = (uint16_t)a0;
    wr8(slot + 0x20, 0);
    wr32(slot + 0x18, rd32(obj + 0x18));
    wr32(slot + 0x1C, rd32(obj + 0x1C));
    wr32(slot + 0x18, (uint32_t)-(int32_t)rd32(slot + 0x18));
    wr32(slot + 0x1C, (uint32_t)-(int32_t)rd32(slot + 0x1C));
    uint16_t rx = (uint16_t)(range >> 16), ry = (uint16_t)range;
    uint16_t d2 = (uint16_t)(rx + rx - 1);
    uint16_t d0 = (uint16_t)((rd8(v_random) & d2) - rx);
    d2 = (uint16_t)(ry + ry - 1);
    uint16_t d1 = (uint16_t)((rd8(v_random + 1) & d2) - ry);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    wr16(slot + 0x10, (uint16_t)(d0 + rd16(obj + 0x10)));
    wr16(slot + 0x14, (uint16_t)(d1 + rd16(obj + 0x14)));
}

/* $0414EE. Plane B's camera, x $A4 less the boss's, y the boss's plus $4C, then clamped. */
void PentapodCamera(uint16_t obj)
{
    wr16(v_camBX, (uint16_t)(0xA4 - rd16(obj + 0x10)));
    wr16(v_camBY, (uint16_t)(rd16(obj + 0x14) + 0x4C));
    CameraBClamp();
}

/* loc_4133E (in pentapod_tail), the defeat. The sound queue's last slot in a frame, the timer
 * stopped, the flash flags 2, every object harmless, both planes shaking 4, the pose 0, state
 * $26 for 8 frames, the x speed 0 and the y speed -1, then the tail again (the flash flags
 * keep it from here). */
void PentapodDefeatStart(uint16_t obj)
{
    wr8(v_soundCountdown, 1);
    set8(v_timerStop, 0);
    wr8(v_flashFlags, 2);
    ObjectsHarmless();
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, 4);
    wr8(obj + 0x4A, 0);
    wr16(obj + 4, 0x26);
    wr8(obj + 0x4B, 8);
    wr32(obj + 0x18, 0);
    wr32(obj + 0x1C, 0xFFFF0000);
    pentapod_tail(obj);
}

/* loc_412E6, the pose, no flash asked and no health left, the defeat, else the parts placed,
 * the camera, two chunk lists by the frame count (/ 8 and / 4), the count up */
static void pentapod_tail(uint16_t obj)
{
    PentapodPose(obj);
    if (!bit8(v_flashFlags, 2) && !bit8(v_flashFlags, 1) && !rd16(v_bossHealth)) {
        PentapodDefeatStart(obj);
        return;
    }
    PentapodPlaceParts(obj);
    PentapodCamera(obj);
    PentapodChunks(rd16(ROOT_FRAMES) >> 3, PENTA_CHUNKS_A);
    PentapodChunks(rd16(ROOT_FRAMES) >> 2, PENTA_CHUNKS_B);
    wr16(ROOT_FRAMES, rd16(ROOT_FRAMES) + 1);
}

/* ---- the states ---- */

/* $040CEE. Type $1C0, the boss. The flash colours reset, then its state (d7 is 4 on the way,
 * read by nothing here). */
void Pentapod(uint16_t obj)
{
    FlashColoursDefault();
    BossStateRel(obj, PENTA_STATES);
}

/* $040D34. State 0, the flash flags 6, every other object cleared, +$4B $80, the frame count
 * 0, state 2. */
void PentapodInit(uint16_t obj)
{
    wr8(v_flashFlags, 6);
    ClearObjectsBut(0x1C0, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr8(obj + 0x4B, 0x80);
    wr16(ROOT_FRAMES, 0);
}

/* $040D56. State 2, once no job runs, state 4, the boxes, the flash list reset (d7 6), the
 * attribute $4300 and the parts built from PENTA_PARTS, the root's own first (its type kept
 * across), status bits $D00, at ($200, $100), moving left at 1, the pose 0, facing left,
 * the first chunks. */
void PentapodBuild(uint16_t obj)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    ObjectsBoxes(PENTA_BOXES);
    FlashResetList();
    uint16_t type = rd16(obj);
    wr16(obj + 0xE, 0x4300);
    PentapodBuildParts(PENTA_PARTS, obj, obj);
    wr16(obj, type);
    wr16(obj + 2, rd16(obj + 2) | 0xD00);
    wr32(obj + 0x10, 0x02000000);
    wr32(obj + 0x14, 0x01000000);
    wr32(obj + 0x18, 0xFFFF0000);
    wr8(obj + 0x4A, 0);
    wr16(obj + 0xE, rd16(obj + 0xE) | 0x800);
    DrawChunks(PENTA_FIRST);
}

/* loc_40E48, +$4B down, the bob, past stage x $160 the x speed stays, else it is 0, the tail */
static void pentapod_drift(uint16_t obj)
{
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    PentapodBobSpeed(obj);
    if (!(rd32(obj + 0x10) > 0x1600000u)) wr32(obj + 0x18, 0);
    pentapod_tail(obj);
}

/* $040E24. State 4, the message 5, state 6, the drift. */
void PentapodMessage(uint16_t obj)
{
    MessageStart(5);
    wr16(obj + 4, rd16(obj + 4) + 2);
    pentapod_drift(obj);
}

/* $040E34. State 6, the drift until the message's timer runs out, then the flash flags
 * cleared, the camera's least x $A0 less, state 8. */
void PentapodMessageWait(uint16_t obj)
{
    if (!rd16(v_stageTimer)) {
        wr8(v_flashFlags, 0);
        wr16(v_camMinX, rd16(v_camMinX) - 0xA0);
        wr16(obj + 4, rd16(obj + 4) + 2);
    }
    pentapod_drift(obj);
}

/* loc_40ECA (in PentapodIdle), an attack at random, from PICK_NEAR within $80 of the player
 * in x, else PICK_FAR */
static void pentapod_choose(uint16_t obj)
{
    uint16_t dx, dy;
    uint32_t one;
    uint16_t d = PlayerDistance(obj, &dx, &dy, &one);
    weighted_jump(d < 0x80 ? PICK_NEAR : PICK_FAR, obj);
}

/* $040E9A. State 8, +$4B down, out, an attack is chosen. Else the bob, +6's high byte 0, the
 * turn, the pose 0 (4 while bit 4 of +$4B is set), the tail. */
void PentapodIdle(uint16_t obj)
{
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    if (!rd8(obj + 0x4B)) {
        pentapod_choose(obj);
        return;
    }
    PentapodBobSpeed(obj);
    wr8(obj + 6, 0);
    PentapodTurn(obj);
    wr8(obj + 0x4A, 0);
    if (bit8(obj + 0x4B, 4)) wr8(obj + 0x4A, 4);
    pentapod_tail(obj);
}

/* $040E8E. State $A, the counter 2 more, the aim at the player (offset 0), then as state 8. */
void PentapodFace(uint16_t obj)
{
    wr16(v_bossCounter, rd16(v_bossCounter) + 2);
    PentapodAim(obj, 0);
    PentapodIdle(obj);
}

/* $040E62. State $16, and every attack's end, state 8 for $40 frames with the x speed 0, the
 * counter at $100 or less, state $A for $C0 frames instead, the limbs harmless, the tail. */
void PentapodAttackEnd(uint16_t obj)
{
    wr16(obj + 4, 8);
    wr8(obj + 0x4B, 0x40);
    wr32(obj + 0x18, 0);
    if (!((int16_t)rd16(v_bossCounter) > 0x100)) {
        wr8(obj + 0x4B, 0xC0);
        wr16(obj + 4, 0xA);
    }
    PentapodHarmless(obj);
    pentapod_tail(obj);
}

/* $040F5E (reached through PICK_FAR). The dash, state $C for $30 frames, the pose 4, the
 * limbs hostile. */
void PentapodDashStart(uint16_t obj)
{
    wr16(obj + 4, 0xC);
    wr8(obj + 0x4B, 0x30);
    wr8(obj + 0x4A, 4);
    PentapodHostile(obj);
    pentapod_tail(obj);
}

/* $040F76. State $C, the aim (offset 0) and the turn for +$4B frames, then the pose 0, state
 * $E for $C frames, +6 $100 facing right (0 left), and its first frame. */
void PentapodDashAim(uint16_t obj)
{
    PentapodAim(obj, 0);
    PentapodTurn(obj);
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    if (rd8(obj + 0x4B)) {
        pentapod_tail(obj);
        return;
    }
    wr8(obj + 0x4A, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr8(obj + 0x4B, 0xC);
    uint16_t way = 0;
    if (!bit8(obj + 0xE, 3)) way = 0x100;
    wr16(obj + 6, way);
    PentapodDashOut(obj);
}

/* $040FAC. States $E and $12, the speeds grow by the vector times 4 for +$4B frames, then
 * the next state for $C frames, the pose 4, and its first frame. */
void PentapodDashOut(uint16_t obj)
{
    uint32_t d1;
    uint32_t d0 = PentapodVector(obj, 2, &d1);
    wr32(obj + 0x18, rd32(obj + 0x18) + d1);
    wr32(obj + 0x1C, rd32(obj + 0x1C) + d0);
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    if (rd8(obj + 0x4B)) {
        pentapod_tail(obj);
        return;
    }
    wr8(obj + 0x4B, 0xC);
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr8(obj + 0x4A, 4);
    PentapodDashBack(obj);
}

/* $040FD4. States $10 and $14, the speeds shrink by the vector times 4, at the arena's edge
 * the attack ends, after +$4B frames (the edge checked again) the next state for $C frames,
 * the pose 0, the counter $40 less. */
void PentapodDashBack(uint16_t obj)
{
    uint32_t d1;
    uint32_t d0 = PentapodVector(obj, 2, &d1);
    wr32(obj + 0x18, rd32(obj + 0x18) - d1);
    wr32(obj + 0x1C, rd32(obj + 0x1C) - d0);
    if (PentapodEdge(obj)) {
        PentapodAttackEnd(obj);
        return;
    }
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    if (rd8(obj + 0x4B)) {
        pentapod_tail(obj);
        return;
    }
    if (PentapodEdge(obj)) {
        PentapodAttackEnd(obj);
        return;
    }
    wr8(obj + 0x4B, 0xC);
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr8(obj + 0x4A, 0);
    wr16(v_bossCounter, rd16(v_bossCounter) - 0x40);
    pentapod_tail(obj);
}

/* $041016 (reached through PICK_NEAR). The spin, state $18 for $30 frames, the pose 4, the
 * limbs hostile. */
void PentapodSpinStart(uint16_t obj)
{
    wr16(obj + 4, 0x18);
    wr8(obj + 0x4B, 0x30);
    wr8(obj + 0x4A, 4);
    PentapodHostile(obj);
    pentapod_tail(obj);
}

/* $041030. State $18, the aim (offset $20) and the turn for +$4B frames, then the pose 6,
 * state $1A for $30 frames, the counter $50 less. */
void PentapodSpinAim(uint16_t obj)
{
    PentapodAim(obj, 0x20);
    PentapodTurn(obj);
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    if (rd8(obj + 0x4B)) {
        pentapod_tail(obj);
        return;
    }
    wr8(obj + 0x4A, 6);
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr8(obj + 0x4B, 0x30);
    wr16(v_bossCounter, rd16(v_bossCounter) - 0x50);
    pentapod_tail(obj);
}

/* $04105E. State $1A, +$4B frames, then the attack ends. */
void PentapodSpinWait(uint16_t obj)
{
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    if (rd8(obj + 0x4B)) {
        pentapod_tail(obj);
        return;
    }
    PentapodAttackEnd(obj);
}

/* $04106A (reached through PICK_FAR). The dive, state $1C for $30 frames, the pose 8, the y
 * speed 0, the limbs hostile. */
void PentapodDiveStart(uint16_t obj)
{
    wr16(obj + 4, 0x1C);
    wr8(obj + 0x4B, 0x30);
    wr8(obj + 0x4A, 8);
    wr32(obj + 0x1C, 0);
    PentapodHostile(obj);
    pentapod_tail(obj);
}

/* $041088. State $1C, the x speed the vector's x times 4 the other way, the y speed a quarter
 * of the way to y $C0, the aim (offset $40) and the turn for +$4B frames, then state $1E for
 * $10 frames with the speeds 0, and its first frame. */
void PentapodDiveAim(uint16_t obj)
{
    uint32_t d1;
    PentapodVector(obj, 2, &d1);
    wr32(obj + 0x18, (uint32_t)-(int32_t)d1);
    wr32(obj + 0x1C, (uint32_t)((int32_t)(0xC00000u - rd32(obj + 0x14)) >> 2));
    PentapodAim(obj, 0x40);
    PentapodTurn(obj);
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    if (rd8(obj + 0x4B)) {
        pentapod_tail(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr8(obj + 0x4B, 0x10);
    wr32(obj + 0x18, 0);
    wr32(obj + 0x1C, 0);
    PentapodDive(obj);
}

/* loc_41138 (reached through both picks, and from the dive), the whirl, state $22 for $38
 * frames, the pose $A, the counter $148 less, the limbs hostile. */
void PentapodWhirlStart(uint16_t obj)
{
    wr16(obj + 4, 0x22);
    wr8(obj + 0x4B, 0x38);
    wr8(obj + 0x4A, 0xA);
    wr16(v_bossCounter, rd16(v_bossCounter) - 0x148);
    PentapodHostile(obj);
    pentapod_tail(obj);
}

/* loc_41112, at the arena's edge the attack ends, above y $110 the tail, else both planes
 * shake 4, the y speed turns round and the whirl begins */
static void pentapod_dive_check(uint16_t obj)
{
    if (PentapodEdge(obj)) {
        PentapodAttackEnd(obj);
        return;
    }
    if (rd16(obj + 0x14) < 0x110) {
        pentapod_tail(obj);
        return;
    }
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, 4);
    wr32(obj + 0x1C, (uint32_t)-(int32_t)rd32(obj + 0x1C));
    PentapodWhirlStart(obj);
}

/* $0410CE. State $1E, the speeds grow by the vector times 4 for +$4B frames (the dive's
 * check each), then state $20 for $10 frames, the counter $140 less, and its first frame. */
void PentapodDive(uint16_t obj)
{
    uint32_t d1;
    uint32_t d0 = PentapodVector(obj, 2, &d1);
    wr32(obj + 0x18, rd32(obj + 0x18) + d1);
    wr32(obj + 0x1C, rd32(obj + 0x1C) + d0);
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    if (rd8(obj + 0x4B)) {
        pentapod_dive_check(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr8(obj + 0x4B, 0x10);
    wr16(v_bossCounter, rd16(v_bossCounter) - 0x140);
    PentapodDiveBack(obj);
}

/* $0410F6. State $20, the speeds shrink by the vector times 4 for +$4B frames (the dive's
 * check each), then the attack ends. */
void PentapodDiveBack(uint16_t obj)
{
    uint32_t d1;
    uint32_t d0 = PentapodVector(obj, 2, &d1);
    wr32(obj + 0x18, rd32(obj + 0x18) - d1);
    wr32(obj + 0x1C, rd32(obj + 0x1C) - d0);
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    if (rd8(obj + 0x4B)) {
        pentapod_dive_check(obj);
        return;
    }
    PentapodAttackEnd(obj);
}

/* $041158. State $22, the body turns $C a frame for +$4B frames, the x speed losing a
 * sixteenth a frame, the bob, then the attack ends. */
void PentapodWhirl(uint16_t obj)
{
    wr16(obj + 0x56, rd16(obj + 0x56) + 0xC);
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    if (!rd8(obj + 0x4B)) {
        PentapodAttackEnd(obj);
        return;
    }
    int32_t vx = (int32_t)rd32(obj + 0x18);
    wr32(obj + 0x18, (uint32_t)(vx - (vx >> 4)));
    PentapodBobSpeed(obj);
    pentapod_tail(obj);
}

/* $041178 (reached through PICK_FAR). The wobble, state $24 for $60 frames, the pose 6, the
 * y speed 0. */
void PentapodWobbleStart(uint16_t obj)
{
    wr16(obj + 4, 0x24);
    wr8(obj + 0x4B, 0x60);
    wr8(obj + 0x4A, 6);
    wr32(obj + 0x1C, 0);
    pentapod_tail(obj);
}

/* $041192. State $24, the body turns by PENTA_WOBBLE's step of (+$4B / 4) for +$4B frames,
 * then the whirl begins. */
void PentapodWobble(uint16_t obj)
{
    uint16_t at = (uint16_t)(rd8(obj + 0x4B) >> 2) & 7;
    int16_t step = (int16_t)(int8_t)rom8(PENTA_WOBBLE + at);
    wr16(obj + 0x56, (uint16_t)(rd16(obj + 0x56) + (uint16_t)step));
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    if (rd8(obj + 0x4B)) {
        pentapod_tail(obj);
        return;
    }
    PentapodWhirlStart(obj);
}

/* $041384. State $26, +$4B frames of the tail, then state $28, the root harmless, and the
 * parts but the root made type $1C4 (status $CD40), each thrown at 4 times the sines of a
 * random angle (x the other axis, y the sine negated), its count 0, turning by a random
 * -16..15, harmless, then its first frame. */
void PentapodDefeat(uint16_t obj)
{
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    if (rd8(obj + 0x4B)) {
        pentapod_tail(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr8(obj + 0x21, 0);
    uint16_t n = (uint16_t)(rd16(ROOT_PARTS) - 2);
    uint16_t part = obj + 0x60;
    for (;;) {
        wr16(part, 0x1C4);
        wr16(part + 2, 0xCD40);
        uint32_t r = Random();
        r = (r << 8) | (r >> 24);
        uint16_t at = (uint16_t)r & 0x1FE;
        int16_t d0 = (int16_t)rom16(SINE + at);
        int16_t d1 = (int16_t)rom16(SINE - 0x80 + at);
        d0 = (int16_t)-d0;
        wr32(part + 0x18, (uint32_t)(d1 * 4));
        wr32(part + 0x1C, (uint32_t)(d0 * 4));
        wr8(part + 0x4B, 0);
        r = Random();
        r = (r << 8) | (r >> 24);
        int16_t turn = (int16_t)(int8_t)r;
        turn >>= 3;
        wr16(part + 0x5C, (uint16_t)turn);
        wr8(part + 0x21, 0);
        part += 0x60;
        if (n-- == 0) break;
    }
    PentapodDefeatFall(obj);
}

/* $0413F6. State $28, $800 of gravity, to y $1C0 debris within ($20, $20) of it and the
 * camera, below, +$4B $40, state $2A, and the parts' counts 1, 2, 3... */
void PentapodDefeatFall(uint16_t obj)
{
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x800);
    if (!(rd16(obj + 0x14) > 0x1C0)) {
        PentapodDebris(obj, 0x200020);
        PentapodCamera(obj);
        return;
    }
    wr8(obj + 0x4B, 0x40);
    wr16(obj + 4, rd16(obj + 4) + 2);
    uint16_t count = 1;
    uint16_t n = (uint16_t)(rd16(ROOT_PARTS) - 2);
    uint16_t part = obj + 0x60;
    for (;;) {
        wr8(part + 0x4B, (uint8_t)count);
        count++;
        part += 0x60;
        if (n-- == 0) break;
    }
}

/* $04143E. State $2A, both planes shake 4 for +$4B frames, then the slot is freed (type 0). */
void PentapodDefeatShake(uint16_t obj)
{
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, 4);
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    if (rd8(obj + 0x4B)) return;
    wr16(obj, 0);
}
