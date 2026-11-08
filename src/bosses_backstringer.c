/* Back Stringer's objects, the boss itself (type $314, a metasprite of 21 parts, the root and
 * 20 parts), the weights it drops on the plate (type $318), the plate (type $320), the strands
 * of its lash (type $10 while whole, $324 falling), its shells ($328, $360) and the pieces it
 * comes apart into ($358). No recorded run reached the boss (the scripted player never gets to
 * it), everything but StringerDrop is ported from the listing alone.
 *
 * The root's fields are spread over its parts' slots (each $60 on), +$C the pose's frames, +$56
 * its way (0 right, $100 left), +$58 the script's cursor, +$B4/+$114 parts 1 and 2's radii,
 * +$B6, +$116, +$176... the parts' angles, +$11C/+$11E a timer and a value, +$17C/+$17E a count
 * and the walk's way, +$1DE, +$23E a pose began this frame, +$29C the pose's index, +$29E the
 * lash's grab (0 free, 2 holding, negative off), +$2FC (long) the lash's length, +$3BC the
 * flight's speed, +$41C the choices before a turn, +$47C/+$47E the weights' count and delay,
 * +$4DC the jump's colour step. */
#include "game.h"

#define SINE            0x01B514u   /* words, by the angle from +0, the other axis from -$80 */
#define STRINGER_STATES 0x044712u   /* the state table (word offsets from STRINGER_BASE) */
#define STRINGER_BASE   0x044740u
#define STRINGER_ARTS   0x03516Cu   /* the metasprite's three lists */
#define STRINGER_RADII  0x0351C0u
#define STRINGER_LINKS  0x0351D6u
#define STRINGER_BOXES  0x01BDC0u   /* its parts' boxes (ObjectsBoxes) */
#define STRINGER_POSES  0x0454F2u   /* the poses the scripts name, 20 angle bytes each */
#define STRINGER_RESTS  0x035200u   /* the joints' rest angles (AnglesTween's offsets) */
#define HEAD_ARTS       0x045012u   /* the two heads' arts, 4 by the angle's quarter each */
#define COLOUR_CYCLE    0x044F8Eu   /* three colours' cycles, 8 words each */
#define STRAND_ARTS     0x045220u   /* a falling strand's art words and sizes by +$48 */
#define STRAND_SIZES    0x045226u
#define SCRIPT_TEST     0x045432u   /* the pose scripts */
#define SCRIPT_STAND    0x04543Cu
#define SCRIPT_FLY      0x04544Eu
#define SCRIPT_TURN_R   0x045460u
#define SCRIPT_TURN_L   0x045472u
#define SCRIPT_LAND     0x045484u
#define SCRIPT_IDLE     0x04549Eu
#define SCRIPT_CROUCH   0x0454A8u
#define SCRIPT_LASH     0x0454B2u
#define SCRIPT_WALK     0x0454C4u
#define SCRIPT_JUMP     0x0454D6u
#define JOINTS          0x9600u     /* 20 angle tweens (a value in 8.8 and its step) */
#define STRANDS         0xD9A0u     /* the lash's six strands and its tip, type $10 */
#define PLATE           0xC680u     /* the plate's slot (StringerDrop, type $320) */
#define STAGE_OBJ       0xC620u     /* the stage's first object, its state (+4) is set at the landing */
#define PART_TIP        0xCD40u     /* part 17 of the root at $C6E0, the lash's root */
#define PART_5          0xC8C0u
#define PART_8          0xC9E0u
#define PIECES_FROM     0xC740u     /* the parts turned to pieces at the defeat (parts 1 to 20) */
#define PLAYER_ATTR     (PLAYER_OBJ + 0xEu)

/* d3 as the pieces' routine (StringerPiece -> PartFrameD3) finds it, the object loop sets no
 * d3, so it is the last routine's to write it. The listing shows two writers before the pieces
 * run, StringerPieces (the defeat's frame, the last piece's x speed, a long) and, each frame
 * the root's StringerDefeatFlash flashes, FlashLine1 -> TintColours -> TintLevels (d3.w = the
 * level times $100). Once the flash ends (+$48 under $100) nothing before the pieces in the
 * object loop writes d3 (StringerDrop, DeleteObject's ClearSlot, d0 only), the stage object at
 * $C620 and the frame's earlier code are not traced here, so the last value is kept. */
static uint32_t stringer_d3;

static void stringer_choose(uint16_t obj);
static void stringer_draw(uint16_t obj);

/* ---- the metasprite's looks ---- */

/* loc_44FE2, `part`'s art from the four of HEAD_ARTS at `index` by the angle d0 plus a quarter
 * turn (the half turn flips it both ways, `root`'s +$54 at 0 flips it vertically). */
static void head_art(uint16_t part, uint16_t angle, uint16_t index, uint16_t root)
{
    angle = (uint16_t)(angle + 0x20) & 0x1FE;
    if ((int16_t)(angle - 0x100) >= 0) wr16(part + 0xE, rd16(part + 0xE) ^ 0x1800);
    if (!rd16(root + 0x54)) wr16(part + 0xE, rd16(part + 0xE) ^ 0x800);
    angle = (uint16_t)((((int16_t)angle >> 4) & 0xC) + index);
    wr32(part + 8, rom32(HEAD_ARTS + angle));
}

/* $044FDA. head_art for the part a0 by its angle plus the root's. */
void StringerHeadArt(uint16_t part, uint16_t index, uint16_t obj)
{
    head_art(part, (uint16_t)(rd16(part + 0x56) + rd16(obj + 0x56)), index, obj);
}

/* $044FBE. The two heads (parts 1 and 2), attributes $8300 and $9B00, their arts. */
void StringerHeads(uint16_t obj)
{
    uint16_t part = obj + 0x60;
    wr16(part + 0xE, 0x8300);
    StringerHeadArt(part, 0, obj);
    part += 0x60;
    wr16(part + 0xE, 0x9B00);
    StringerHeadArt(part, 16, obj);
}

/* $044F60. Three colours of line 3 (and of the base copy $80 on) cycle every 4 frames. */
void StringerColours(void)
{
    uint16_t at = (uint16_t)(((int16_t)rd16(v_gameFrames) >> 2) & 0xE);
    uint16_t a0 = v_palette + 0x74;
    wr16(a0 + 0x80, rom16(COLOUR_CYCLE + at));
    wr16(a0, rom16(COLOUR_CYCLE + at));
    a0 += 2;
    wr16(a0 + 0x80, rom16(COLOUR_CYCLE + 0x10 + at));
    wr16(a0, rom16(COLOUR_CYCLE + 0x10 + at));
    a0 += 2;
    wr16(a0 + 0x80, rom16(COLOUR_CYCLE + 0x20 + at));
    wr16(a0, rom16(COLOUR_CYCLE + 0x20 + at));
}

/* loc_44F50, the colours, the heads, the 21 parts placed and drawn */
static void stringer_draw(uint16_t obj)
{
    StringerColours();
    StringerHeads(obj);
    MetaUpdateScaled(obj, 20);
}

/* $045032. Line 1's colours 1-12 from the base copy, by +$4DC (even), colour +$4DC/2 $ECC from
 * 2 on, and the next $A40 from $C to $14. */
void StringerColoursShift(uint16_t obj)
{
    for (int i = 0; i < 12; i++) wr16(v_palette + 0x22 + 2 * i, rd16(v_palette + 0xA2 + 2 * i));
    uint16_t at = rd16(obj + 0x4DC) & 0xFFFE;
    if ((int16_t)(at - 2) >= 0) wr16(v_palette + 0x22 + at, 0xECC);
    if ((int16_t)(at - 0x16) < 0 && (int16_t)(at - 0xC) >= 0) wr16(v_palette + 0x24 + at, 0xA40);
}

/* $0452FE (in StringerAnimate). The parts' angles from the joints' whole bytes, twice each
 * parts 1 and 2 their own, then threes (3-5, 6-8, ... 18-20) each adding up along its chain. */
static void stringer_angles(uint16_t obj)
{
    wr16(obj + 0xB6, (uint16_t)(rd8(JOINTS) << 1));
    wr16(obj + 0x116, (uint16_t)(rd8(JOINTS + 4) << 1));
    uint16_t at = JOINTS + 8, off = 0x176, d2 = 0, d3;
    for (int chain = 0; chain < 6; chain++) {
        d2 = (uint16_t)(rd8(at) << 1);
        wr16(obj + off, d2);
        d3 = (uint16_t)((rd8(at + 4) << 1) + d2) & 0x1FE;
        wr16(obj + off + 0x60, d3);
        d2 = (uint16_t)((rd8(at + 8) << 1) + d3) & 0x1FE;
        wr16(obj + off + 0xC0, d2);
        at += 0xC;
        off += 0x120;
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
}

/* $045410. The pose a0 in d3 frames, the joints' tweens to it from the rest angles, +$C. */
void StringerPoseSet(uint16_t frames, uint32_t pose, uint16_t obj)
{
    wr16(obj + 0xC, frames);
    AnglesTween(pose, STRINGER_RESTS, JOINTS, frames, 19);
}

/* $04526C. The script at a1 (+$58 its cursor, +$C the pose's frames left, +$29C its index,
 * +$23E set when a pose begins), when the frames run out, the next entry, $80 xx a sound,
 * $FFFE the end (the cursor stays negative, nothing more), $FFFF back to the start, else the
 * pose (the high byte its frames, the low the tween's) and its offset from STRINGER_POSES.
 * Then a frame off, the joints stepped and the parts' angles. */
void StringerAnimate(uint32_t script, uint16_t obj)
{
    wr16(obj + 0x23E, 0);
    if ((int16_t)rd16(obj + 0xC) < 0) {
        for (;;) {
            uint16_t at = rd16(obj + 0x58);
            if ((int16_t)at < 0) {
                stringer_angles(obj);
                return;
            }
            if (rom8(script + at) == 0x80) {
                QueueSoundUnless2(rom8(script + at + 1));
                wr16(obj + 0x58, rd16(obj + 0x58) + 2);
                at = rd16(obj + 0x58);
            }
            uint16_t entry = rom16(script + at);
            if (entry == 0xFFFE) {
                wr16(obj + 0x58, entry);
                return;
            }
            if (entry == 0xFFFF) {
                wr16(obj + 0x58, 0);
                wr16(obj + 0x29C, 0);
                continue;
            }
            wr16(v_scratch, entry);
            uint32_t pose = STRINGER_POSES + (uint32_t)(int32_t)(int16_t)rom16(script + at + 2);
            StringerPoseSet(entry & 0xFF, pose, obj);
            wr16(obj + 0xC, rd8(v_scratch));
            wr16(obj + 0x58, rd16(obj + 0x58) + 4);
            wr16(obj + 0x29C, rd16(obj + 0x29C) + 1);
            wr16(obj + 0x23E, rd16(obj + 0x23E) + 1);
            if ((int16_t)rd16(obj + 0xC) < 0) {
                stringer_angles(obj);
                return;
            }
            break;
        }
    }
    wr16(obj + 0xC, rd16(obj + 0xC) - 1);
    AnglesStep(JOINTS, 19);
    stringer_angles(obj);
}

/* $04522C. The flight, the speed +$3BC ($3C as a pose begins, 4 less a frame) over 4 along the
 * way +$56 less a quarter turn (x by the sine table's angle, y by the other axis). */
void StringerMove(uint16_t obj)
{
    if (rd16(obj + 0x23E)) wr16(obj + 0x3BC, 0x3C);
    wr16(obj + 0x3BC, rd16(obj + 0x3BC) - 4);
    uint16_t at = (uint16_t)(rd16(obj + 0x56) - 0x80) & 0x1FE;
    int16_t sy = (int16_t)rom16(SINE - 0x80 + at), sx = (int16_t)rom16(SINE + at);
    int16_t speed = (int16_t)rd16(obj + 0x3BC) >> 2;
    int32_t dy = sy * speed, dx = sx * speed;
    wr32(obj + 0x14, rd32(obj + 0x14) + (uint32_t)dy);
    wr32(obj + 0x10, rd32(obj + 0x10) + (uint32_t)dx);
    reg_d2 = (uint32_t)dx;
}

/* ---- the lash's strands ---- */

/* $04506E. The six strands and the tip at STRANDS, type $10, attributes $C3E7, the tip's
 * $C3EB with the art $500, size $F8F8, no collision, boxes $08/$18 $FA/$06. */
void StringerStrandsInit(void)
{
    uint16_t a0 = STRANDS;
    for (int i = 0; i < 6; i++) {
        wr16(a0, 0x10);
        wr16(a0 + 2, 0);
        wr16(a0 + 0xE, 0xC3E7);
        a0 += 0x60;
    }
    wr16(a0, 0x10);
    wr16(a0 + 2, 0);
    wr16(a0 + 0xE, 0xC3EB);
    wr16(a0 + 8, 0x500);
    wr16(a0 + 0xA, 0xF8F8);
    wr8(a0 + 0x21, 0);
    wr32(a0 + 0x2C, 0x0818FA06);
}

/* $0450B2. The lash drawn in, its length 0, the six strands (status $8080, art $300, size
 * $FCF0, bucket $14) at part 2's place, the tip too unless its grab is off (+$29E negative),
 * its grab cleared and its collision set to grab (2). */
void StringerStrandsReset(uint16_t obj)
{
    wr32(obj + 0x2FC, 0);
    uint16_t a0 = STRANDS;
    for (int i = 0; i < 6; i++) {
        wr16(a0, 0x10);
        wr16(a0 + 2, 0x8080);
        wr16(a0 + 8, 0x300);
        wr16(a0 + 0xA, 0xFCF0);
        wr8(a0 + 0x20, 0x14);
        wr16(a0 + 0x10, rd16(obj + 0xD0));
        wr16(a0 + 0x14, rd16(obj + 0xD4));
        a0 += 0x60;
    }
    if ((int16_t)rd16(obj + 0x29E) < 0) return;
    wr16(a0 + 0x10, rd16(obj + 0xD0));
    wr16(a0 + 0x14, rd16(obj + 0xD4));
    wr16(obj + 0x29E, 0);
    wr8(a0 + 0x21, 2);
    wr8(a0 + 0x22, 0);
}

/* $04510E. The strands down from part 2's y, +$2FC apart (their attribute's bit 11 by the
 * frame's parity), the tip $10 above the last, then the grab, the tip hit (bit 1 of its +$22)
 * takes the player (v_grabFlags bit 1, +$29E 2, the player's bit 4), held, it keeps the hold
 * on (bits 0 and 2, $C8 to escape) at the tip's place, let go, +$29E is 0 again. */
void StringerStrandsPlace(uint16_t obj)
{
    uint32_t step = rd32(obj + 0x2FC);
    uint32_t y = step + rd32(obj + 0xD4);
    int bit = bit8(v_gameFrames + 1, 0) ? 3 : 0;
    uint16_t a0 = STRANDS;
    for (int i = 0; i < 6; i++) {
        wr16(a0 + 0xE, rd16(a0 + 0xE) & 0xF7FF);
        set8(a0 + 0xE, bit);
        wr32(a0 + 0x14, y);
        y += step;
        a0 += 0x60;
    }
    wr16(a0 + 0x14, (uint16_t)(rd16(a0 - 0x4C) - 0x10));
    int16_t grab = (int16_t)rd16(obj + 0x29E);
    if (grab < 0) return;
    if (grab == 0) {
        int hit = bit8(a0 + 0x22, 1);
        clr8(a0 + 0x22, 1);
        if (!hit) return;
        wr16(a0 + 2, 0x8080);
        set8(v_grabFlags, 1);
        wr16(obj + 0x29E, 2);
        set8(PLAYER_ATTR, 4);
    }
    int held = bit8(v_grabFlags, 1);
    clr8(v_grabFlags, 1);
    if (!held) {
        wr16(obj + 0x29E, 0);
        return;
    }
    set8(PLAYER_ATTR, 7);
    wr16(v_grabEscape, 0xC8);
    set8(v_grabFlags, 0);
    set8(v_grabFlags, 2);
    wr16(v_grabX, rd16(a0 + 0x10));
    wr16(v_grabY, rd16(a0 + 0x14));
}

/* $0451AA. The strands let fall, type $324 (status $8480, 6 frames, the y speed's whole word
 * -1, -2, ... -6), the tip stopped and harmless, the grab 0, the player's bit 4 cleared. */
void StringerStrandsFall(uint16_t obj)
{
    uint16_t vy = 0xFFFF;
    uint16_t a0 = STRANDS;
    for (int i = 0; i < 6; i++) {
        wr16(a0, 0x324);
        wr16(a0 + 2, 0x8480);
        wr16(a0 + 0x48, 6);
        wr16(a0 + 0x1C, vy);
        vy--;
        a0 += 0x60;
    }
    wr16(obj + 0x29E, 0);
    wr16(a0 + 2, 0);
    wr8(a0 + 0x21, 0);
    clr8(PLAYER_ATTR, 4);
}

/* $0451E6. Type $324 (reached by no code that runs), a falling strand. +$48 counts down, out,
 * it is a plain type $10 again, stopped. Else its attribute's bit 11 follows the frame's parity
 * and its art and size come from STRAND_ARTS by +$48. */
void StringerStrandPiece(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) < 0) {
        wr16(obj, 0x10);
        wr16(obj + 2, 0);
        return;
    }
    set8(obj + 0xE, 3);
    if (!bit8(v_gameFrames + 1, 0)) clr8(obj + 0xE, 3);
    uint16_t at = rd16(obj + 0x48) & 6;
    wr16(obj + 8, rom16(STRAND_ARTS + at));
    wr16(obj + 0xA, rom16(STRAND_SIZES + at));
}

/* ---- the weights and the shells ---- */

/* $0456EC. Every $20 frames while the plate is there, a weight (type $318, art $EC406, bucket
 * 4, hits 2, at y $14F and a random x within $80 of $120, kept at +$5C and +$5E) in a free
 * slot, +$47C counting them down, at -1, +$47E more waits of $20 frames pass (then 7 and $B). */
void StringerWeightsSpawn(uint16_t obj)
{
    if (!rd16(PLATE)) return;
    if (rd16(v_gameFrames) & 0x1F) return;
    if ((int16_t)rd16(obj + 0x47C) < 0) {
        wr16(obj + 0x47E, rd16(obj + 0x47E) - 1);
        if ((int16_t)rd16(obj + 0x47E) >= 0) return;
        wr16(obj + 0x47C, 7);
        wr16(obj + 0x47E, 0xB);
    }
    uint16_t slot, type;
    if (!FreeSlot28Down(&slot, &type)) return;
    wr16(obj + 0x47C, rd16(obj + 0x47C) - 1);
    wr16(slot, 0x318);
    wr16(slot + 2, 0xCD00);
    wr16(slot + 0xE, 0x8300);
    wr32(slot + 8, 0xEC406);
    wr8(slot + 0x20, 4);
    wr8(slot + 0x21, 0x80);
    wr32(slot + 0x28, 0xF404FC04);
    wr16(slot + 0x24, 2);
    wr16(slot + 0x14, 0x14F);
    wr16(slot + 0x10, (uint16_t)((rd16(v_random) & 0xFF) - 0x80 + 0x120));
    wr16(slot + 0x5C, rd16(slot + 0x10));
    wr16(slot + 0x5E, rd16(slot + 0x10));
}

/* $0458C0. The weight's x speed, a random word times 4, negated while bit 1 of the frame
 * count is clear. */
void StringerWeightDrift(uint16_t obj)
{
    int32_t v = (int32_t)(int16_t)rd16(v_random) << 2;
    if (!bit8(v_gameFrames + 1, 1)) v = -v;
    wr32(obj + 0x18, (uint32_t)v);
}

/* $04577C. Type $318 (reached by no code that runs), a weight. Gone (bit 4) without the plate
 * or from y $17C. While the spawn delay runs, or shot out (+$24 negative), it is knocked
 * (sound $BB, harmless, flipped vertically, up at 3, a random x drift). Its attribute's bit
 * 11 follows bit 2 of +$48 (counting up each frame). Knocked, it falls at $4000 more a
 * frame, blinking (bit 7 of +2). Else, in state 0, every 8 frames its goal x (+$5E) moves at
 * random within 8 of +$5C, its x speed leans toward the goal between -2 and 2 (changing by
 * $1000 a frame), its y speed grows $1800 a frame and is set back to -2.25 whenever its whole
 * part reaches -1 (a hover), once 10 above the plate's y it lands, state 2, stopped, falling
 * at $4000, +$48 a random $20-$5F. In state 2 it asks the plate to drop (bit 0 of its +$5E,
 * its +$5C up) and sits 10 below the plate's y. */
void StringerWeight(uint16_t obj)
{
    if (!rd16(PLATE) || (int16_t)(rd16(obj + 0x14) - 0x17C) >= 0) {
        set8(obj + 2, 4);
        return;
    }
    if ((int16_t)rd16(v_spawnDelay) >= 0 || (int16_t)rd16(obj + 0x24) < 0) {
        QueueSoundUnless2(0xBB);
        wr8(obj + 0x21, 0);
        wr16(obj + 0x24, 0);
        wr16(obj + 0xE, rd16(obj + 0xE) ^ 0x1000);
        wr32(obj + 0x1C, 0xFFFD0000);
        StringerWeightDrift(obj);
    }
    set8(obj + 0xE, 3);
    wr16(obj + 0x48, rd16(obj + 0x48) + 1);
    if (!bit8(obj + 0x49, 2)) clr8(obj + 0xE, 3);
    if (!rd8(obj + 0x21)) {
        wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x4000);
        set8(obj + 2, 7);
        if (!bit8(v_gameFrames + 1, 0)) clr8(obj + 2, 7);
        return;
    }
    if (rd16(obj + 4)) {
        set8(PLATE + 0x5E, 0);
        wr16(PLATE + 0x5C, rd16(PLATE + 0x5C) + 1);
        wr16(obj + 0x14, (uint16_t)(rd16(PLATE + 0x14) + 0xA));
        return;
    }
    if (!(rd16(obj + 0x48) & 7))
        wr16(obj + 0x5E, (uint16_t)((rd16(v_random) & 0xF) - 8 + rd16(obj + 0x5C)));
    if ((int16_t)(rd16(obj + 0x5E) - rd16(obj + 0x10)) < 0) {
        if ((int16_t)rd16(obj + 0x18) >= 0 || (int16_t)(rd16(obj + 0x18) - 0xFFFE) >= 0)
            wr32(obj + 0x18, rd32(obj + 0x18) - 0x1000);
    } else {
        if ((int16_t)rd16(obj + 0x18) < 0 || (int16_t)(rd16(obj + 0x18) - 2) < 0)
            wr32(obj + 0x18, rd32(obj + 0x18) + 0x1000);
    }
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x1800);
    if ((int16_t)(rd16(obj + 0x1C) - 0xFFFF) >= 0) wr32(obj + 0x1C, 0xFFFDC000);
    if ((int16_t)((uint16_t)(rd16(obj + 0x14) - 0xA) - rd16(PLATE + 0x14)) >= 0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr32(obj + 0x18, 0);
    wr32(obj + 0x1C, 0x4000);
    wr16(obj + 0x48, (uint16_t)((rd16(v_random) & 0x3F) + 0x20));
}

/* $0458F6. A shell (type $328, art $EC412, attribute $A300, a target, boxes $FE02 $FE02, $88
 * to destroy, falling at 1) at (d5, d6), turning by d7, its pieces' turn d3, its angle d4. */
void StringerShellThrow(uint16_t spin, uint16_t angle, uint16_t x, uint16_t y, uint16_t turn)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot, 0x328);
    wr16(slot + 2, 0xCC80);
    wr32(slot + 8, 0xEC412);
    wr16(slot + 0xE, 0xA300);
    wr8(slot + 0x21, 0x40);
    wr32(slot + 0x2C, 0xFE02FE02);
    wr16(slot + 0x26, 0x88);
    wr16(slot + 0x1C, 1);
    wr16(slot + 0x10, x);
    wr16(slot + 0x14, y);
    wr16(slot + 0x48, turn);
    wr16(slot + 0x4E, spin);
    wr16(slot + 0x56, angle);
}

/* $0458D8. Two shells from part 1's place, $10 up, one turning 8 at the angle $180 (spin 2),
 * one turning -8 at $80 (spin -2). */
void StringerShellsThrow(uint16_t obj)
{
    uint16_t x = rd16(obj + 0x70), y = (uint16_t)(rd16(obj + 0x74) - 0x10);
    StringerShellThrow(2, 0x180, x, y, 8);
    StringerShellThrow(0xFFFE, 0x80, x, y, 0xFFF8);
}

/* ---- the pieces ---- */

/* $044ECC. n+1 parts from `slot` on made pieces (type $358, status $CC00, harmless) spinning
 * by `spin` (+$48), thrown along their angle +$56 (x 16 times the sine, y 8 times the other
 * axis less 3) and turning by +$5C, which alternates -32 and 32 (d4, negated each time, the
 * second call carries on from the first). The slot after the last is returned. */
uint16_t StringerPieces(uint16_t slot, uint16_t spin, uint16_t n, uint16_t *turn)
{
    for (;;) {
        wr16(slot, 0x358);
        wr16(slot + 2, 0xCC00);
        wr8(slot + 0x21, 0);
        wr16(slot + 0x48, spin);
        uint16_t at = rd16(slot + 0x56);
        int32_t vy = (int32_t)(int16_t)rom16(SINE - 0x80 + at) << 3;
        int32_t vx = (int32_t)(int16_t)rom16(SINE + at) << 4;
        wr32(slot + 0x1C, (uint32_t)vy);
        wr32(slot + 0x18, (uint32_t)vx);
        wr32(slot + 0x1C, rd32(slot + 0x1C) + 0xFFFD0000u);
        *turn = (uint16_t)-*turn;
        wr16(slot + 0x5C, *turn);
        slot += 0x60;
        reg_d2 = (uint32_t)vy;
        stringer_d3 = (uint32_t)vx;
        if (n-- == 0) break;
    }
    return slot;
}

/* $045A90. Type $358 (reached by no code that runs), a piece of the boss. Gone (bit 4) from y
 * $170, else falling $2000 a frame more and turning by +$5C. Spinning (+$48 set), its own
 * rotated art with the mirror from d3 (see stringer_d3), else (the two heads) the head art at
 * +$4A by its angle, attribute $8300. */
void StringerPiece(uint16_t obj)
{
    if ((int16_t)(rd16(obj + 0x14) - 0x170) >= 0) {
        set8(obj + 2, 4);
        return;
    }
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x2000);
    wr16(obj + 0x56, rd16(obj + 0x56) + rd16(obj + 0x5C));
    if (rd16(obj + 0x48)) {
        PartFrameD3(obj, (uint16_t)stringer_d3);
        return;
    }
    uint16_t angle = rd16(obj + 0x56);
    wr16(obj + 0xE, 0x8300);
    head_art(obj, angle, rd16(obj + 0x4A), obj);
}

/* ---- the boss's states ---- */

/* loc_44E6E (in BackStringer), the defeat. The sound queue's last slot in a frame, the timer
 * stopped, the flash flags 2, the spawn delay 8, +8 clear, both planes shaking 6, state $28
 * with $280 frames (+$48), the root hidden (+2 0) and harmless, parts 1 and 2 keep the head
 * arts 0 and $10 (+$AA, +$10A), parts 1 to 20 become pieces, the heads not spinning. */
void StringerDefeatStart(uint16_t obj)
{
    wr8(v_soundCountdown, 1);
    set8(v_timerStop, 0);
    wr8(v_flashFlags, 2);
    wr16(v_spawnDelay, 8);
    wr16(obj + 8, 0);
    wr16(v_shakeLevelA, 6);
    wr16(v_shakeLevelB, 6);
    wr16(obj + 4, 0x28);
    wr16(obj + 2, 0);
    wr8(obj + 0x21, 0);
    wr16(obj + 0x48, 0x280);
    wr16(obj + 0xAA, 0);
    wr16(obj + 0x10A, 0x10);
    uint16_t turn = 32;
    uint16_t slot = StringerPieces(PIECES_FROM, 0, 1, &turn);
    StringerPieces(slot, 2, 17, &turn);
}

/* $0446AE. Type $314, Back Stringer. Started (+4 and +8 set), no flash asked (bits 1, 2 of
 * v_flashFlags) and no health left ends it, else the flash colours reset, +$BC its x in the
 * stage, and hit (bit 7 of +2) its size $F4F4 ($F6F4 facing left). Then its state (+4). */
void BackStringer(uint16_t obj)
{
    if (rd16(obj + 4) && rd16(obj + 8)) {
        if (!bit8(v_flashFlags, 2) && !bit8(v_flashFlags, 1) && !rd16(v_bossHealth)) {
            StringerDefeatStart(obj);
            return;
        }
        FlashColoursDefault();
        wr16(obj + 0xBC, (uint16_t)(rd16(v_camX) + rd16(obj + 0x10)));
        if (bit8(obj + 2, 7)) {
            wr16(obj + 0xA, 0xF4F4);
            if (rd16(obj + 0x56) == 0x100) wr16(obj + 0xA, 0xF6F4);
        }
    }
    BossState(obj, STRINGER_STATES, STRINGER_BASE);
}

/* $044740. State 0, +8 clear, once no job runs, state 2 and the music $8C. */
void StringerWaitMusic(uint16_t obj)
{
    wr16(obj + 8, 0);
    if ((int16_t)rd16(v_jobKind) < 0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    PlayMusic(0x8C);
}

/* $044864. State 6, down (the flight script, the move) to above y $EA, then state 8, the
 * script restarted, +$11C $140 frames, sound $E5, the stage object's state $1E. */
void StringerDescend(uint16_t obj)
{
    if ((int16_t)(rd16(obj + 0x14) - 0xEA) >= 0) {
        StringerAnimate(SCRIPT_FLY, obj);
        StringerMove(obj);
        stringer_draw(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0x11C, 0x140);
    QueueSoundUnless2(0xE5);
    wr16(STAGE_OBJ + 4, 0x1E);
    StringerLanding(obj);
}

/* loc_4484A (in StringerBuild), state 6 at ($120, $1C0), +$48 and +$4A itself, then
 * StringerDescend. */
static void stringer_descend_start(uint16_t obj)
{
    wr16(obj + 4, 6);
    wr16(obj + 0x48, obj);
    wr16(obj + 0x4A, obj);
    wr16(obj + 0x10, 0x120);
    wr16(obj + 0x14, 0x1C0);
    StringerDescend(obj);
}

/* $04475A. State 2, +8 up, the metasprite built (attribute $8300, 21 parts), type $314,
 * status $8D00, parts 1 and 2's $C000, the six chains' parts get collision bits 1, 3 and 2
 * (+$20 of parts 3-5, 6-8, ...), the strands, the boxes, +$1DE 2, then the descent. */
void StringerBuild(uint16_t obj)
{
    wr16(obj + 8, rd16(obj + 8) + 1);
    wr16(v_scratch, 0x8300);
    MetaBuildRoot(obj, 20, STRINGER_ARTS, STRINGER_RADII, STRINGER_LINKS, obj);
    wr16(obj, 0x314);
    wr16(obj + 2, 0x8D00);
    wr16(obj + 6, 0);
    wr16(obj + 0x62, 0xC000);
    wr16(obj + 0xC2, 0xC000);
    reg_d2 = (reg_d2 & 0xFFFFFF00u) | 2;
    uint16_t a0 = obj;
    for (int i = 0; i < 6; i++) {
        wr8(a0 + 0x140, rd8(a0 + 0x140) | 1);
        wr8(a0 + 0x1A0, rd8(a0 + 0x1A0) | 3);
        wr8(a0 + 0x200, rd8(a0 + 0x200) | 2);
        a0 += 0x120;
    }
    StringerStrandsInit();
    ObjectsBoxes(STRINGER_BOXES);
    wr16(obj + 0x1DE, 2);
    stringer_descend_start(obj);
}

/* $0447FA. State 4 (reached from itself only, a test left in), A pressed resets it to
 * ($120, $110), B lets the strands fall, up and down lengthen and shorten the lash by 1,
 * the strands placed, the test script, facing right, drawn. */
void StringerTest(uint16_t obj)
{
    if (bit8(v_padPressed, 6)) {
        wr16(obj + 4, 4);
        wr16(obj + 0x10, 0x120);
        wr16(obj + 0x14, 0x110);
        wr8(v_flashFlags, 0);
        wr16(obj + 0x48, obj);
        wr16(obj + 0x4A, obj);
        StringerStrandsReset(obj);
        return;
    }
    if (bit8(v_padPressed, 5)) StringerStrandsFall(obj);
    if (bit8(v_padHeld, 0)) wr32(obj + 0x2FC, rd32(obj + 0x2FC) - 0x10000);
    if (bit8(v_padHeld, 1)) wr32(obj + 0x2FC, rd32(obj + 0x2FC) + 0x10000);
    StringerStrandsPlace(obj);
    StringerAnimate(SCRIPT_TEST, obj);
    wr16(obj + 0x56, 0);
    stringer_draw(obj);
}

/* $0448A2. State 8, plane A shaking 2, +$11C frames of the landing script with part 1's
 * radius a random 8-$17, then state $A for $30 frames, the radius $18. */
void StringerLanding(uint16_t obj)
{
    wr16(v_shakeLevelA, 2);
    wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
    if ((int16_t)rd16(obj + 0x11C) < 0) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        wr16(obj + 0x58, 0);
        wr16(obj + 0xC, 0xFFFF);
        wr16(obj + 0xB4, 0x18);
        wr16(obj + 0x11C, 0x30);
        StringerSettle(obj);
        return;
    }
    wr16(obj + 0xB4, (uint16_t)((rd16(v_gameFrames) & 0xF) + 8));
    StringerAnimate(SCRIPT_LAND, obj);
    stringer_draw(obj);
}

/* $0448E6. State $A, +$11C frames of the idle script, then state $C, the script restarted. */
void StringerSettle(uint16_t obj)
{
    wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
    if ((int16_t)rd16(obj + 0x11C) < 0) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        wr16(obj + 0x58, 0);
        wr16(obj + 0xC, 0xFFFF);
        StringerTurnRound(obj);
        return;
    }
    StringerAnimate(SCRIPT_IDLE, obj);
    stringer_draw(obj);
}

/* loc_44920, the script, the move, the draw */
static void stringer_fly_pose(uint32_t script, uint16_t obj)
{
    StringerAnimate(script, obj);
    StringerMove(obj);
    stringer_draw(obj);
}

/* $044908. State $C, the way turns 8 a frame (the turning script, the move) to $100, then
 * state $E. */
void StringerTurnRound(uint16_t obj)
{
    wr16(obj + 0x56, (uint16_t)(rd16(obj + 0x56) + 8) & 0x1F8);
    if (rd16(obj + 0x56) != 0x100) {
        stringer_fly_pose(SCRIPT_TURN_R, obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    StringerRise(obj);
}

/* $044930. State $E, the flight script and the move while above y $140, then state $10. */
void StringerRise(uint16_t obj)
{
    if ((int16_t)(rd16(obj + 0x14) - 0x140) < 0) {
        stringer_fly_pose(SCRIPT_FLY, obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    StringerTurnBack(obj);
}

/* $04493E. State $10, the way turns 8 a frame round to 0, then state $12 for $40 frames. */
void StringerTurnBack(uint16_t obj)
{
    wr16(obj + 0x56, (uint16_t)(rd16(obj + 0x56) + 8) & 0x1F8);
    if (rd16(obj + 0x56)) {
        stringer_fly_pose(SCRIPT_TURN_R, obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x11C, 0x40);
    StringerWaitMessage(obj);
}

/* loc_449FE, the standing script, drawn */
static void stringer_stand(uint16_t obj)
{
    StringerAnimate(SCRIPT_STAND, obj);
    stringer_draw(obj);
}

/* $044956. State $12, +$11C frames standing, then state $14 and the message 1. */
void StringerWaitMessage(uint16_t obj)
{
    wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
    if ((int16_t)rd16(obj + 0x11C) >= 0) {
        stringer_stand(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    MessageStart(1);
    StringerMessage(obj);
}

/* $04496A. State $14, standing while the message's timer runs, then the flash flags clear,
 * +$41C 7, the weights' count -1 and delay 4, and the first choice. */
void StringerMessage(uint16_t obj)
{
    if (rd16(v_stageTimer)) {
        stringer_stand(obj);
        return;
    }
    wr8(v_flashFlags, 0);
    wr16(obj + 0x41C, 7);
    wr16(obj + 0x47C, 0xFFFF);
    wr16(obj + 0x47E, 4);
    stringer_choose(obj);
}

/* loc_44988, the choice between moves. +$41C down, out, it is a random 2-5 again and the boss
 * turns round (state $26 facing left, $24 facing right). Else state $16 (the idle) for a random
 * $C-$2B frames, +$48 and +$4A itself, the script restarted. */
static void stringer_choose(uint16_t obj)
{
    wr16(obj + 0x41C, rd16(obj + 0x41C) - 1);
    if ((int16_t)rd16(obj + 0x41C) < 0) {
        wr16(obj + 0x41C, (uint16_t)((rd8(v_random) & 3) + 2));
        if (rd16(obj + 0x56)) StringerTurnLeftStart(obj);
        else StringerTurnRightStart(obj);
        return;
    }
    wr16(obj + 0x11C, (uint16_t)((rd16(v_random) & 0x1F) + 0xC));
    wr16(obj + 4, 0x16);
    wr16(obj + 0x48, obj);
    wr16(obj + 0x4A, obj);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    StringerIdle(obj);
}

/* loc_449F0, the idle script, drawn */
static void stringer_idle_pose(uint16_t obj)
{
    StringerAnimate(SCRIPT_IDLE, obj);
    stringer_draw(obj);
}

/* $0449D0. State $16, the weights, +$11C frames idle, then the final phase once the plate is
 * at y $140 or below, or the health is under $1600, else a walk. */
void StringerIdle(uint16_t obj)
{
    StringerWeightsSpawn(obj);
    wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
    if ((int16_t)rd16(obj + 0x11C) < 0) {
        if ((int16_t)(rd16(PLATE + 0x14) - 0x140) >= 0 || (int16_t)(rd16(v_bossHealth) - 0x1600) < 0) {
            StringerFinalStart(obj);
            return;
        }
        StringerWalkStart(obj);
        return;
    }
    stringer_idle_pose(obj);
}

/* loc_44A0C (in StringerIdle), state $18, the script and the pose index cleared, +$17C a
 * random 1-8 of steps and +$17E the way, toward the player (0 when over it), or, between x
 * $90 and $1B0 one time in four, a random way with no steps, facing left it is negated. */
void StringerWalkStart(uint16_t obj)
{
    wr16(obj + 4, 0x18);
    wr16(obj + 0x48, obj);
    wr16(obj + 0x4A, obj);
    wr16(obj + 0x23E, 0);
    wr16(obj + 0x58, 0);
    wr16(obj + 0x29C, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0x17C, (uint16_t)((rd8(v_random + 2) & 7) + 1));
    int random_way = 0;
    if ((int16_t)(rd16(obj + 0x10) - 0x90) >= 0 && (int16_t)(rd16(obj + 0x10) - 0x1B0) < 0
        && !(rd8(v_random) & 3))
        random_way = 1;
    if (!random_way) {
        uint16_t d1 = (uint16_t)(rd16(v_playerX) - rd16(obj + 0x10));
        if (d1) {
            wr16(obj + 0x17E, d1);
            goto way_set;
        }
    }
    wr16(obj + 0x17E, rd16(v_random) & 0x8000);
    wr16(obj + 0x17C, 0);
way_set:
    if (rd16(obj + 0x56)) wr16(obj + 0x17E, (uint16_t)-rd16(obj + 0x17E));
    StringerWalk(obj);
}

/* $044A80. State $18, the weights. As a pose begins, the way +$17E follows the player's side
 * (facing left, the other way), at pose 1 +$48 is part 8 (part 5 walking left), at pose 3 the
 * reverse, at pose 1 a step is taken off, facing right, out of steps, or within $30 of the
 * player seven times in eight, a jump, facing left, two steps off, out of them or within $20
 * of the player, a crouch. Else the walking script. */
void StringerWalk(uint16_t obj)
{
    StringerWeightsSpawn(obj);
    if (rd16(obj + 0x23E)) {
        uint16_t d0 = PART_8, d1 = PART_5;
        uint16_t pose = rd16(obj + 0x29C);
        int16_t d2 = (int16_t)(rd16(v_playerX) - rd16(obj + 0x10));
        if (rd16(obj + 0x56)) d2 = (int16_t)-d2;
        if ((int16_t)rd16(obj + 0x17E) >= 0) {
            if (d2 < 0) wr16(obj + 0x17E, (uint16_t)-rd16(obj + 0x17E));
        } else {
            if (d2 >= 0) wr16(obj + 0x17E, (uint16_t)-rd16(obj + 0x17E));
        }
        reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)d2;
        if (pose == 1) {
            if ((int16_t)rd16(obj + 0x17E) < 0) { uint16_t t = d0; d0 = d1; d1 = t; }
            wr16(obj + 0x48, d0);
        } else if (pose == 3) {
            if ((int16_t)rd16(obj + 0x17E) < 0) { uint16_t t = d0; d0 = d1; d1 = t; }
            wr16(obj + 0x48, d1);
        }
        if (pose == 1) {
            uint16_t dx = (uint16_t)(rd16(v_playerX) - rd16(obj + 0x10));
            if ((int16_t)dx < 0) dx = (uint16_t)-dx;
            if (!rd16(obj + 0x56)) {
                wr16(obj + 0x17C, rd16(obj + 0x17C) - 1);
                if ((int16_t)rd16(obj + 0x17C) < 0) {
                    StringerJumpStart(obj);
                    return;
                }
                if ((int16_t)(dx - 0x30) < 0 && (rd16(v_random) & 7)) {
                    StringerJumpStart(obj);
                    return;
                }
            } else {
                wr16(obj + 0x17C, rd16(obj + 0x17C) - 2);
                if ((int16_t)rd16(obj + 0x17C) < 0 || (int16_t)(dx - 0x20) < 0) {
                    StringerCrouchStart(obj);
                    return;
                }
            }
        }
    }
    StringerAnimate(SCRIPT_WALK, obj);
    stringer_draw(obj);
}

/* loc_44B30 (in StringerWalk), state $1A, +$48 itself and +$4A the lash's root, the script
 * and the pose index cleared, the colour step $18. */
void StringerJumpStart(uint16_t obj)
{
    wr16(obj + 4, 0x1A);
    wr16(obj + 0x48, obj);
    wr16(obj + 0x4A, PART_TIP);
    wr16(obj + 0x58, 0);
    wr16(obj + 0x29C, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0x4DC, 0x18);
    StringerJump(obj);
}

/* $044B54. State $1A, the colours shift as +$4DC runs down to -1, the script over, y $13E and
 * a new choice. At pose 4 the radii of parts 1 and 2 grow to $18 and $1F and, as it begins, two
 * shells are thrown, at pose 2 they shrink every other frame. The jumping script. */
void StringerJump(uint16_t obj)
{
    StringerColoursShift(obj);
    if ((int16_t)rd16(obj + 0x4DC) >= 0) wr16(obj + 0x4DC, rd16(obj + 0x4DC) - 1);
    if ((int16_t)rd16(obj + 0x58) < 0) {
        wr16(obj + 0x14, 0x13E);
        stringer_choose(obj);
        return;
    }
    if (rd16(obj + 0x29C) == 4) {
        if ((int16_t)(rd16(obj + 0xB4) - 0x18) < 0) wr16(obj + 0xB4, rd16(obj + 0xB4) + 1);
        if ((int16_t)(rd16(obj + 0x114) - 0x1F) < 0) wr16(obj + 0x114, rd16(obj + 0x114) + 1);
        if (rd16(obj + 0x23E)) StringerShellsThrow(obj);
    } else if (rd16(obj + 0x29C) == 2 && !bit8(v_gameFrames + 1, 0)) {
        wr16(obj + 0xB4, rd16(obj + 0xB4) - 1);
        wr16(obj + 0x114, rd16(obj + 0x114) - 1);
    }
    StringerAnimate(SCRIPT_JUMP, obj);
    stringer_draw(obj);
}

/* loc_44BC4 (in StringerWalk), state $1C, +$48 and +$4A itself, the script and the pose
 * index cleared, $10 frames. */
void StringerCrouchStart(uint16_t obj)
{
    wr16(obj + 4, 0x1C);
    wr16(obj + 0x48, obj);
    wr16(obj + 0x4A, obj);
    wr16(obj + 0x58, 0);
    wr16(obj + 0x29C, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0x17C, 0x10);
    StringerCrouch(obj);
}

/* $044BE6. State $1C, the weights, +$17C frames of the crouching script, parts 1 and 2's radii
 * $18 and $1F, 2 and 4 less on the frames with bit 1 of +$17C set, then state $1E, +$4A the
 * lash's root, the script restarted, sound $B7, the lash drawn in. */
void StringerCrouch(uint16_t obj)
{
    StringerWeightsSpawn(obj);
    wr16(obj + 0x17C, rd16(obj + 0x17C) - 1);
    if ((int16_t)rd16(obj + 0x17C) < 0) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        wr16(obj + 0x4A, PART_TIP);
        wr16(obj + 0x58, 0);
        wr16(obj + 0xC, 0xFFFF);
        QueueSoundUnless2(0xB7);
        StringerStrandsReset(obj);
        StringerLash(obj);
        return;
    }
    wr16(obj + 0xB4, 0x18);
    wr16(obj + 0x114, 0x1F);
    if (bit8(obj + 0x17D, 1)) {
        wr16(obj + 0xB4, rd16(obj + 0xB4) - 2);
        wr16(obj + 0x114, rd16(obj + 0x114) - 4);
    }
    StringerAnimate(SCRIPT_CROUCH, obj);
    stringer_draw(obj);
}

/* loc_44C5A, the strands placed, the lashing script, drawn */
static void stringer_lash_pose(uint16_t obj)
{
    StringerStrandsPlace(obj);
    StringerAnimate(SCRIPT_LASH, obj);
    stringer_draw(obj);
}

/* loc_44C96 (in StringerLash), state $22 at y $13E, +$4A itself, the script restarted, 2
 * frames, the strands let fall. */
static void stringer_lash_end(uint16_t obj)
{
    wr16(obj + 4, 0x22);
    wr16(obj + 0x14, 0x13E);
    wr16(obj + 0x4A, obj);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0x17C, 2);
    StringerStrandsFall(obj);
    StringerLashWait(obj);
}

/* $044C3C. State $1E, the weights, the lash grows 1.375 a frame (upward, its length negative)
 * to -$20, then, holding the player (+$29E set), state $20 at y $13E, +$4A itself, the script
 * restarted, else the end of the lash. */
void StringerLash(uint16_t obj)
{
    StringerWeightsSpawn(obj);
    wr32(obj + 0x2FC, rd32(obj + 0x2FC) - 0x16000);
    if ((int16_t)(rd16(obj + 0x2FC) - 0xFFE0) >= 0) {
        stringer_lash_pose(obj);
        return;
    }
    if (rd16(obj + 0x29E)) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        wr16(obj + 0x14, 0x13E);
        wr16(obj + 0x4A, obj);
        wr16(obj + 0x58, 0);
        wr16(obj + 0xC, 0xFFFF);
        StringerLashBack(obj);
        return;
    }
    stringer_lash_end(obj);
}

/* $044C84. State $20, the lash shortens 1 a frame while negative or under $12, then its end. */
void StringerLashBack(uint16_t obj)
{
    wr32(obj + 0x2FC, rd32(obj + 0x2FC) + 0x10000);
    if ((int32_t)rd32(obj + 0x2FC) < 0 || (int16_t)(rd16(obj + 0x2FC) - 0x12) < 0) {
        stringer_lash_pose(obj);
        return;
    }
    stringer_lash_end(obj);
}

/* $044CBA. State $22, +$17C frames idle, then a new choice. */
void StringerLashWait(uint16_t obj)
{
    wr16(obj + 0x17C, rd16(obj + 0x17C) - 1);
    if ((int16_t)rd16(obj + 0x17C) < 0) {
        stringer_choose(obj);
        return;
    }
    stringer_idle_pose(obj);
}

/* $044CDA. The turn's step +$11C, 8, or -8 left of x $120, +$48 and +$4A itself, the script
 * restarted. */
void StringerTurnSet(uint16_t obj)
{
    uint16_t step = 8;
    if ((int16_t)(rd16(obj + 0x10) - 0x120) < 0) step = 0xFFF8;
    wr16(obj + 0x11C, step);
    wr16(obj + 0x48, obj);
    wr16(obj + 0x4A, obj);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
}

/* loc_44CC6 (in stringer_choose), state $26, the turn set, the turn toward 0. */
void StringerTurnLeftStart(uint16_t obj)
{
    wr16(obj + 4, 0x26);
    StringerTurnSet(obj);
    StringerTurnLeft(obj);
}

/* loc_44CD0 (in stringer_choose), state $24, the turn set, the turn toward $100. */
void StringerTurnRightStart(uint16_t obj)
{
    wr16(obj + 4, 0x24);
    StringerTurnSet(obj);
    StringerTurnRight(obj);
}

/* loc_44D12, the weights, the way turned by +$11C (the turning script of its sign), drawn */
static void stringer_turn_step(uint16_t obj)
{
    StringerWeightsSpawn(obj);
    uint16_t step = rd16(obj + 0x11C);
    wr16(obj + 0x56, (uint16_t)(rd16(obj + 0x56) + step) & 0x1F8);
    StringerAnimate((int16_t)step < 0 ? SCRIPT_TURN_L : SCRIPT_TURN_R, obj);
    stringer_draw(obj);
}

/* $044CFE. State $24, the turn until the way is $100, then a new choice. */
void StringerTurnRight(uint16_t obj)
{
    if (rd16(obj + 0x56) == 0x100) {
        stringer_choose(obj);
        return;
    }
    stringer_turn_step(obj);
}

/* $044D0A. State $26, the turn until the way is 0, then a new choice. */
void StringerTurnLeft(uint16_t obj)
{
    if (!rd16(obj + 0x56)) {
        stringer_choose(obj);
        return;
    }
    stringer_turn_step(obj);
}

/* loc_44D3C (in StringerIdle), the final phase, state $2A, +$48 and +$4A itself, the script
 * and the pose index cleared, the goal way $180, +$11E $10, $40 frames. */
void StringerFinalStart(uint16_t obj)
{
    wr16(obj + 4, 0x2A);
    wr16(obj + 0x48, obj);
    wr16(obj + 0x4A, obj);
    wr16(obj + 0x58, 0);
    wr16(obj + 0x29C, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0x11C, 0x180);
    wr16(obj + 0x11E, 0x10);
    wr16(obj + 0x17C, 0x40);
    StringerFinalWait(obj);
}

/* $044D6A. State $2A, +$17C frames of the flight script with both planes shaking 2, then
 * state $2C, parts 1 and 2's collision $50. */
void StringerFinalWait(uint16_t obj)
{
    wr16(obj + 0x17C, rd16(obj + 0x17C) - 1);
    if ((int16_t)rd16(obj + 0x17C) >= 0) {
        wr16(v_shakeLevelA, 2);
        wr16(v_shakeLevelB, 2);
        StringerAnimate(SCRIPT_FLY, obj);
        stringer_draw(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr8(obj + 0x81, 0x50);
    wr8(obj + 0xE1, 0x50);
    StringerFinalSpin(obj);
}

/* $044D9A. State $2C, both planes shaking 2, the way turns 8 a frame the short way round to
 * the goal +$11C (the turning script of its sign, the move). At the goal (the flight script)
 * outside x $A0-$1A0 or y $B0-$140 a new goal at once, $180 right of $1A0, $80 left of $A0,
 * 0 at or below y $140, $100 above $B0 (+$11E -1), inside, +$11E frames pass, then the goal is
 * toward the player, rounded to 8 (for $80 frames), or random (for 8-$17 frames), by the
 * random's bit 8. */
void StringerFinalSpin(uint16_t obj)
{
    wr16(v_shakeLevelA, 2);
    wr16(v_shakeLevelB, 2);
    int16_t d2 = (int16_t)(rd16(obj + 0x11C) - rd16(obj + 0x56));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)d2;
    uint32_t script;
    int plus;
    if (d2 < 0) {
        plus = (int16_t)(d2 - 0xFF00) < 0;
    } else if (d2) {
        plus = (int16_t)(d2 - 0x100) < 0;
    } else {
        script = SCRIPT_FLY;
        uint16_t goal = 0x180;
        int inside = 0;
        if ((int16_t)(rd16(obj + 0x10) - 0x1A0) < 0) {
            goal = 0x80;
            if ((int16_t)(rd16(obj + 0x10) - 0xA0) >= 0) {
                goal = 0;
                if ((int16_t)(rd16(obj + 0x14) - 0x140) < 0) {
                    goal = 0x100;
                    if ((int16_t)(rd16(obj + 0x14) - 0xB0) >= 0) inside = 1;
                }
            }
        }
        if (!inside) {
            wr16(obj + 0x11E, 0xFFFF);
            wr16(obj + 0x11C, goal);
        } else {
            wr16(obj + 0x11E, rd16(obj + 0x11E) - 1);
            if ((int16_t)rd16(obj + 0x11E) < 0) {
                if (bit8(v_random + 1, 0)) {
                    uint32_t d1 = 0, a0;
                    uint16_t to = (uint16_t)(AngleToPlayer(obj, &d1, &a0) + 0x80) & 0x1F8;
                    reg_d2 = (reg_d2 & 0xFFFF0000u) | to;
                    wr16(obj + 0x11C, to);
                    wr16(obj + 0x11E, 0x80);
                } else {
                    /* d0's high byte is the state's (0), the byte alone */
                    wr16(obj + 0x11C, rd8(v_random) & 0xF8);
                    wr16(obj + 0x11E, (uint16_t)((rd8(v_random + 1) & 0xF) + 8));
                }
            }
        }
        wr16(obj + 0x56, rd16(obj + 0x56) & 0x1F8);
        stringer_fly_pose(script, obj);
        return;
    }
    if (plus) {
        wr16(obj + 0x56, rd16(obj + 0x56) + 8);
        script = SCRIPT_TURN_R;
    } else {
        wr16(obj + 0x56, rd16(obj + 0x56) - 8);
        script = SCRIPT_TURN_L;
    }
    wr16(obj + 0x56, rd16(obj + 0x56) & 0x1F8);
    stringer_fly_pose(script, obj);
}

/* $044F12. State $28, +$48 down from $280, at $27E the sound $B8, at $1E0 the stage's wait
 * $2E, line 1 flashes (FlashLine1) until $100, when the root goes (bit 4) and the stage's
 * step moves on. */
void StringerDefeatFlash(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)(rd16(obj + 0x48) - 0x100) < 0) {
        set8(obj + 2, 4);
        wr16(v_stageStep, rd16(v_stageStep) + 2);
        return;
    }
    if (rd16(obj + 0x48) == 0x27E) QueueSoundUnless2(0xB8);
    if (rd16(obj + 0x48) == 0x1E0) wr16(v_stageTimer, 0x2E);
    uint16_t which;
    stringer_d3 = (stringer_d3 & 0xFFFF0000u) | (uint16_t)(FlashLevel(&which) << 8);   /* TintLevels' d3 */
    FlashLine1();
}

/* ---- the plate and the shells (the only routines here a recorded run reached) ---- */

/* $045696. Type $320, plane B's y follows it ($168 below). Asked (bit 0 of +$5E), it drops
 * +$5C / 16 pixels with a shake of both planes, and stops (flags $1000) from y $170 on, the
 * player is put behind it (bit 7 of its +$E cleared) while above it. */
void StringerDrop(uint16_t obj)
{
    if (bit8(obj + 0x5E, 0)) {
        clr8(obj + 0x5E, 0);
        int32_t drop = 0x1000 * (int16_t)rd16(obj + 0x5C);
        wr32(obj + 0x14, rd32(obj + 0x14) + (uint32_t)drop);
        wr16(obj + 0x5C, 0);
        wr16(v_shakeLevelA, 2);
        wr16(v_shakeLevelB, 3);
        if ((int16_t)(rd16(obj + 0x14) - 0x170) >= 0) {
            wr16(obj + 2, 0x1000);
            return;
        }
    }
    wr16(v_camBY, (uint16_t)(0x168 + rd16(obj + 0x14)));
    wr32(obj + 0x1C, 0);
    if ((int16_t)(rd16(PLAYER_OBJ + 0x14) - rd16(obj + 0x14)) < 0) clr8(PLAYER_OBJ + 0xE, 7);
}

#define SPIN_ATTRS 0x01C972u        /* the spinning pieces' attribute bits by their turn, four words */

/* $045946. Type $328 (reached by no code that runs), a shell. While the spawn delay runs,
 * hit (bit 7 of +$22, killed, bit 4, a big health drop in a slot at its place) it bursts
 * (Spark88Self, $E9584) thrown back an eighth of its speed, else rising $1000 a frame more
 * to above y $90 (then gone), turning by +$4E (its attribute's bits $1800 from $1C972) and by
 * +$48 along its angle (+$56, x 16 times the cosine), every other frame a piece (type $360,
 * $EC42A, turning as it does) thrown back twice its speed. */
void StringerShell(uint16_t obj)
{
    int burst = 1;
    if ((int16_t)rd16(v_spawnDelay) < 0) {
        int hit = bit8(obj + 0x22, 7);
        clr8(obj + 0x22, 7);
        if (!hit) {
            burst = 0;
        } else {
            int killed = bit8(obj + 0x22, 4);
            clr8(obj + 0x22, 4);
            if (killed) {
                uint16_t slot, type;
                if (FreeSlot28Down(&slot, &type)) {
                    DropHealthBig(slot);
                    wr16(slot + 0x10, rd16(obj + 0x10));
                    wr16(slot + 0x14, rd16(obj + 0x14));
                }
            }
        }
    }
    if (burst) {
        wr32(obj + 0x18, (uint32_t)-((int32_t)rd32(obj + 0x18) >> 3));
        wr32(obj + 0x1C, (uint32_t)-((int32_t)rd32(obj + 0x1C) >> 3));
        wr32(obj + 8, 0xE9584);
        Spark88Self(obj);
        return;
    }
    wr32(obj + 0x1C, rd32(obj + 0x1C) - 0x1000);
    if ((int16_t)(rd16(obj + 0x14) - 0x90) < 0) {
        set8(obj + 2, 4);
        return;
    }
    wr16(obj + 0x4C, (rd16(obj + 0x4C) + rd16(obj + 0x4E)) & 6);
    wr16(obj + 0xE, rd16(obj + 0xE) & 0xE7FF);
    wr16(obj + 0xE, rd16(obj + 0xE) | rom16(SPIN_ATTRS + rd16(obj + 0x4C)));
    wr16(obj + 0x56, (rd16(obj + 0x56) + rd16(obj + 0x48)) & 0x1FE);
    wr32(obj + 0x18, (uint32_t)((int32_t)(int16_t)rom16(0x01B514 - 0x80 + rd16(obj + 0x56)) << 4));
    if (bit8(v_gameFrames + 1, 0)) return;
    uint16_t slot, type;
    if (!FreeSlot28Down(&slot, &type)) return;
    wr16(slot + 0x10, rd16(obj + 0x10));
    wr16(slot + 0x14, rd16(obj + 0x14));
    uint32_t vx = (uint32_t)(-(int32_t)rd32(obj + 0x18)) << 1;
    uint32_t vy = (uint32_t)(-(int32_t)rd32(obj + 0x1C)) << 1;
    wr32(slot + 0x18, vx);
    wr32(slot + 0x1C, vy);
    wr32(slot + 0x10, rd32(slot + 0x10) + vx);
    wr32(slot + 0x14, rd32(slot + 0x14) + vy);
    wr16(slot, 0x360);
    wr16(slot + 2, 0xEC80);
    wr16(slot + 0xE, 0xA300);
    wr32(slot + 8, 0xEC42A);
    wr16(slot + 0x4A, rd16(obj + 0x4E));
    wr8(slot + 0x20, 0);
}

/* $045A5A. Type $360 (reached by no code that runs), a shell's piece, turning by +$4A (the
 * attribute's bits $1800 from $1C972) until its +$C reaches $80, then hidden ($1000). */
void StringerShellPiece(uint16_t obj)
{
    if ((int16_t)(rd16(obj + 0xC) - 0x80) >= 0) {
        wr16(obj + 2, 0x1000);
        return;
    }
    wr16(obj + 0x48, (rd16(obj + 0x48) + rd16(obj + 0x4A)) & 6);
    wr16(obj + 0xE, rd16(obj + 0xE) & 0xE7FF);
    wr16(obj + 0xE, rd16(obj + 0xE) | rom16(SPIN_ATTRS + rd16(obj + 0x48)));
}
