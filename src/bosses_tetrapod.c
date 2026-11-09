/* The four-limbed walking boss of type $1C8 (the root at $C620), the Pentapod's sibling, built
 * from a list of 31 parts by PentapodBuildParts (the root and six parts, then four limbs of six
 * parts from +$2A0, +$4E0, +$720 and +$960, whose first part's +$58 is the limb's reach and
 * whose sixth is the tip) with eight more objects at +$BA0 (the beam, type $10). It stands on
 * one limb at a time (TETRA_LIMB, the body's place is worked back from that limb's tip), steps
 * through poses (TETRA_STEP, its counter TETRA_STEP_T and speed TETRA_SPEED), and attacks at
 * random, a lunge, a retreat, a turn. Under health $3000 it falls (states $1E-$24) and comes
 * back swinging (state $1A, TETRA_PHASE set). No recorded run reached any of it, the whole file
 * is ported from the listing. Four copies of the Pentapod's helpers at $04213A, $042234-$042296
 * and $04240A-$04256E are reached by nothing and left out. */
#include "game.h"

#define SINE            0x01B514u   /* words, by the angle from +0, the other axis from -$80 */
#define TETRA_STATES    0x041946u   /* the state table (each entry an offset from itself) */
#define TETRA_PARTS     0x04258Eu   /* the parts' list (PentapodBuildParts) */
#define TETRA_BOXES     0x0426DAu   /* its parts' boxes (ObjectsBoxes) */
#define TETRA_FIRST     0x041A60u   /* the chunks drawn at the start */
#define TETRA_CHUNKS    0x041A88u   /* the chunk lists by the frame count / 4 */
#define TETRA_LIMBS     0x041FA0u   /* the four limbs' offsets from the root (words) */
#define TETRA_PICK      0x041E36u   /* the attacks' weights and offsets */
#define POSE_STEP_A     0x041C3Eu   /* the limbs' angle tables, a limb's four poses each */
#define POSE_STEP_B     0x041C46u
#define POSE_REST       0x041CA6u
#define POSE_LUNGE      0x041CAEu
#define POSE_RETREAT    0x041CCAu
#define BEAM_ART        0x041972u   /* the beam's sprite (attribute, art, size) */
#define TIP_ART_ON      0x0EBEA0u   /* the standing limb's tip, and the others' */
#define TIP_ART_OFF     0x0EBE94u
#define SHOT_SLOTS      0xD280u     /* where the tips' shots go (FreeSlot20) */
#define ROOT_PARTS      0xC67Cu     /* the root's +$5C, its parts */
#define ROOT_FRAMES     0xC67Eu     /* the root's +$5E, its frames */
#define TETRA_LIMB      0xC678u     /* the root's +$58, the standing limb (0, 2, 4, 6) */
#define TETRA_REACH     0xC67Au     /* the root's +$5A, the limbs' reach */
#define TETRA_SWING     0xC6D8u     /* the root's +$B8, the swing's angle step */
#define TETRA_PHASE     0xC6DCu     /* the root's +$BC, 1 once it has fallen */
#define TETRA_ANGLE     0xC6DDu     /* the root's +$BD, the angle to the player, every 16 frames */
#define TETRA_SINK      0xC738u     /* the root's +$118, the beam's y as it sinks */
#define TETRA_SINK_T    0xC73Cu     /* the root's +$11C, the sink's frames */
#define TETRA_ANGLE2    0xC73Eu     /* the root's +$11E, the angle to the player, but every $40 frames */
#define TETRA_SPEED     0xC79Cu     /* the root's +$17C, a step's frames */
#define TETRA_STEP      0xC7F8u     /* the root's +$1D8, the step (0, 4, 8, $C, bit 3 a half) */
#define TETRA_STEP_T    0xC7F9u     /* the root's +$1D9, its frames left */
#define TETRA_WAY       0xC7FCu     /* the root's +$1DC, $FF facing the player's side, 0 the other */
#define TETRA_COUNT     0xC7FDu     /* the root's +$1DD, a random count */

static void tetrapod_frame(uint16_t obj);
static void tetrapod_stand(uint16_t obj);

/* ---- the helpers ---- */

/* $041CE6. The target, TETRA_COUNT a random 0-$1F, at y $120 or above, the distance to the
 * player in x (returned), its low byte added to the count, TETRA_WAY $FF when the player is
 * to the left, below, the way from the body's angle (bit 8 of +$56 / 2 sign-extended... its
 * byte's bit 7 spread), the count $FF, $1FF returned. */
uint16_t TetrapodTarget(uint16_t obj)
{
    wr8(TETRA_COUNT, (uint8_t)(Random() & 0x1F));
    uint16_t d0 = rd16(obj + 0x14);
    if (d0 > 0x120) {
        uint16_t half = rd16(obj + 0x56) >> 1;
        uint16_t ext = (uint16_t)(int16_t)(int8_t)half;
        wr8(TETRA_WAY, (uint8_t)(ext >> 8));
        wr8(TETRA_COUNT, 0xFF);
        return 0x1FF;
    }
    int32_t dx = (int16_t)(uint16_t)(rd16(PLAYER_OBJ + 0x10) - rd16(obj + 0x10));
    uint16_t hi = (uint16_t)((uint32_t)dx >> 16);
    uint16_t lo = (uint16_t)dx;
    if (dx < 0) lo = (uint16_t)-lo;
    wr8(TETRA_COUNT, (uint8_t)(rd8(TETRA_COUNT) + (uint8_t)lo));
    wr8(TETRA_WAY, (uint8_t)hi);
    return lo;
}

/* $041D36. The limb a pose byte names (its bit 4 flipped facing the other way), bits 2-3 pick
 * one of TETRA_LIMBS, the slot in a4, the index times 2 in d0, the byte in d1. */
uint16_t TetrapodLimbSelect(uint16_t pose, uint16_t obj, uint16_t *index, uint16_t *d1)
{
    if (!(rd8(TETRA_WAY) & 0x80)) pose ^= 0x10;
    *d1 = pose;
    *index = (uint16_t)(pose >> 2) & 6;
    return (uint16_t)(obj + rom16(TETRA_LIMBS + *index));
}

/* $041D82. A limb's five segments (from the root a4's next slot) turned toward the angles at
 * a0 (negated when the limb faces left) by a d3rd of the way, their radii +$4C 1 toward d2. */
void TetrapodLimbJoints(uint32_t angles, uint16_t limb, uint16_t radius, uint16_t frames)
{
    uint16_t part = limb + 0x60;
    for (int i = 0; i < 5; i++) {
        int16_t d0 = (int16_t)rom16(angles);
        angles += 2;
        if (bit8(limb + 0xE, 3)) d0 = (int16_t)-d0;
        d0 = (int16_t)(d0 - (int16_t)rd16(part + 0x56));
        d0 = (int16_t)((int32_t)d0 / (int16_t)frames);
        wr16(part + 0x56, (uint16_t)(rd16(part + 0x56) + (uint16_t)d0));
        if (radius != rd16(part + 0x4C)) {
            uint16_t step = 1;
            if ((int16_t)(radius - rd16(part + 0x4C)) < 0) step = 0xFFFF;
            wr16(part + 0x4C, rd16(part + 0x4C) + step);
        }
        part += 0x60;
    }
}

/* $041D58. The limb the pose byte d0 names takes the pose's angles (the table a3's entry of
 * the byte's bits 1-2) over d3 frames, radii toward d2, and d6 becomes the limb's index when
 * the pose's phase (the byte times $20 less the frames, plus $40) is past half. */
uint16_t TetrapodLimbPose(uint16_t pose, uint16_t frames, uint32_t table, uint16_t radius, uint16_t *d6, uint16_t obj)
{
    uint16_t index, d1;
    uint16_t limb = TetrapodLimbSelect(pose, obj, &index, &d1);
    uint16_t phase = (uint16_t)((uint16_t)(d1 << 5) - frames) & 0xFF;
    phase = (uint16_t)((phase & 0xFF00) | (uint8_t)(phase + 0x40));
    if (phase & 0x80) *d6 = index;
    uint32_t angles = table + (d1 & 6);
    angles += (uint32_t)(int32_t)(int16_t)rom16(angles);
    TetrapodLimbJoints(angles, limb, radius, frames);
    return limb;
}

/* $041D54. TetrapodLimbPose with the radius $20. */
uint16_t TetrapodLimbStep(uint16_t pose, uint16_t frames, uint32_t table, uint16_t *d6, uint16_t obj)
{
    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0x20;
    return TetrapodLimbPose(pose, frames, table, 0x20, d6, obj);
}

/* $041DFE. A shot from the tip a5 at the angle d0 (a turn of $100) less a quarter, doubled
 * AimedShotDefault with attribute $8000 in a slot from SHOT_SLOTS. (No slot, the 68k returns
 * with the angle still pushed, a fault no run reached, here it returns.) */
void TetrapodShot(uint16_t angle, uint16_t tip)
{
    angle &= 0xFF;
    angle = (uint16_t)((angle & 0xFF00) | (uint8_t)(angle - 0x40));
    uint16_t slot = SHOT_SLOTS, type;
    if (!FreeSlot20(&slot, &type)) return;
    angle = (uint16_t)(angle + angle);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0x8000;
    AimedShotDefault(slot, tip, 0, 0, 0x8000, angle);
}

/* $041DC6. A random limb's tip shoots at the player. */
void TetrapodShootNow(uint16_t obj)
{
    uint16_t pick = (uint16_t)Random() & 6;
    uint16_t tip = (uint16_t)(obj + rom16(TETRA_LIMBS + pick) + 0x1E0);
    uint8_t angle = AngleByteTo(tip, PLAYER_OBJ);
    TetrapodShot(angle, tip);
}

/* $041DBE. TetrapodShootNow on the harder settings only. */
void TetrapodShoot(uint16_t obj)
{
    if (!rd16(v_difficulty)) return;
    TetrapodShootNow(obj);
}

/* $041FA8. The body stands on the limb a4, its place is the limb's tip less the limb's
 * segments' vectors (the root's angle plus each segment's, by its radius), y at least $E0,
 * the speeds 0. */
void TetrapodStandOn(uint16_t obj, uint16_t limb)
{
    uint16_t angle = rd16(obj + 0x56);
    int32_t x = 0, y = 0;
    uint16_t part = limb;
    for (int i = 0; i < 6; i++) {
        angle += rd16(part + 0x56);
        uint16_t at = angle & 0x1FE;
        int16_t d0 = (int16_t)-(int16_t)rom16(SINE + at);
        int16_t d1 = (int16_t)rom16(SINE - 0x80 + at);
        x -= d1 * (int16_t)rd16(part + 0x4C);
        y -= d0 * (int16_t)rd16(part + 0x4C);
        part += 0x60;
    }
    x += (int32_t)rd32(part - 0x50);
    y += (int32_t)rd32(part - 0x4C);
    wr32(obj + 0x10, (uint32_t)x);
    if (!((uint32_t)y > 0xE00000u)) y = 0xE00000;
    wr32(obj + 0x14, (uint32_t)y);
    wr32(obj + 0x18, 0);
    wr32(obj + 0x1C, 0);
}

/* $042020. A limb's five segments' radii 1 toward d2. */
void TetrapodLimbRadii(uint16_t limb, uint16_t radius)
{
    uint16_t part = limb + 0x60;
    for (int i = 0; i < 5; i++) {
        if (radius != rd16(part + 0x4C)) {
            uint16_t step = 1;
            if ((int16_t)(radius - rd16(part + 0x4C)) < 0) step = 0xFFFF;
            wr16(part + 0x4C, rd16(part + 0x4C) + step);
        }
        part += 0x60;
    }
}

/* $042044. All four limbs' radii toward d2. */
void TetrapodRadii(uint16_t obj, uint16_t radius)
{
    TetrapodLimbRadii(obj + 0x2A0, radius);
    TetrapodLimbRadii(obj + 0x4E0, radius);
    TetrapodLimbRadii(obj + 0x720, radius);
    TetrapodLimbRadii(obj + 0x960, radius);
}

/* $042118. The four limbs' reach (+$58) an eighth of the way toward TETRA_REACH plus each
 * one's word at a3 (four words the caller pushes, here its own array, so no adapter). */
static void TetrapodReach(uint16_t obj, const uint16_t *adds)
{
    uint16_t d2 = 0;
    for (int i = 0; i < 4; i++) {
        uint16_t limb = (uint16_t)(obj + rom16(TETRA_LIMBS + 2 * i));
        d2 = (uint16_t)(rd16(TETRA_REACH) + adds[i] - rd16(limb + 0x58));
        d2 = (uint16_t)((int16_t)d2 >> 3);
        wr16(limb + 0x58, rd16(limb + 0x58) + d2);
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
}

/* $042106. TetrapodReach with d0 for every limb. */
void TetrapodReachAll(uint16_t obj, uint16_t add)
{
    uint16_t adds[4] = { add, add, add, add };
    TetrapodReach(obj, adds);
}

/* $04234A. The limb a4 placed for the swing, its segments' angles all its +$58's byte (the
 * low 7 bits of its magnitude, less $40) and its fifth part's place (its +$58 and +$5C) the
 * limb's root plus its radius along the root's angle plus its own, the change in it negated
 * into the part's speeds. d0 is left as the part's old +$58. */
static uint32_t tetrapod_swing_limb(uint16_t obj, uint16_t limb)
{
    uint16_t d2 = rd16(limb + 0x58);
    if ((int8_t)d2 < 0) {
        d2 = (uint16_t)((d2 & 0xFF00) | (uint8_t)-(int8_t)d2);
        d2 = (uint16_t)((d2 & 0xFF00) | (uint8_t)(d2 - 1));
    }
    d2 = (uint16_t)((d2 & 0x7F) - 0x40);
    uint16_t a3 = limb + 0x60;
    wr16(a3 + 0x56, d2);
    for (int i = 0; i < 5; i++) {
        wr16(a3 + 0x56, rd16(limb + 0xB6));
        a3 += 0x60;
    }
    uint16_t at = (uint16_t)(rd16(obj + 0x56) + rd16(limb + 0x56)) & 0x1FE;
    int16_t s0 = (int16_t)-(int16_t)rom16(SINE + at);
    int16_t s1 = (int16_t)rom16(SINE - 0x80 + at);
    int32_t d0 = s0 * (int16_t)rd16(limb + 0x4C);
    int32_t d1 = s1 * (int16_t)rd16(limb + 0x4C);
    d0 += (int32_t)rd32(a3 - 0x4C);
    d0 -= (int32_t)rd32(limb + 0x14);
    uint32_t old_y = rd32(a3 - 4);
    wr32(a3 - 4, (uint32_t)d0);
    d0 = -(d0 - (int32_t)old_y);
    wr32(a3 - 0x44, (uint32_t)d0);
    d1 += (int32_t)rd32(a3 - 0x50);
    d1 -= (int32_t)rd32(limb + 0x10);
    uint32_t old_x = rd32(a3 - 8);
    wr32(a3 - 8, (uint32_t)d1);
    d1 = -(d1 - (int32_t)old_x);
    wr32(a3 - 0x48, (uint32_t)d1);
    reg_d2 = old_y;
    return old_x;
}

/* $0423CE. The chunk list of a table (a mask word, then offsets from themselves) at the
 * index d0 masked, drawn (PentapodChunks' twin). */
void TetrapodChunks(uint16_t index, uint32_t table)
{
    index &= rom16(table);
    table += 2;
    table += index;
    table += (uint32_t)(int32_t)(int16_t)rom16(table);
    DrawChunks(table);
}

/* $042570. Plane B's camera, x $A8 less the boss's, y the boss's plus $48, then clamped. */
void TetrapodCamera(uint16_t obj)
{
    wr16(v_camBX, (uint16_t)(0xA8 - rd16(obj + 0x10)));
    wr16(v_camBY, (uint16_t)(rd16(obj + 0x14) + 0x48));
    CameraBClamp();
}

/* $042740. The beam's eight objects at +$BA0, status $4000, the sprite BEAM_ART, type $10,
 * the root's attribute, bucket $C8. */
void TetrapodBeamInit(uint16_t obj)
{
    uint16_t a4 = obj + 0xBA0;
    for (int i = 0; i < 8; i++) {
        wr16(a4 + 2, 0x4000);
        wr32(a4 + 8, BEAM_ART);
        wr16(a4, 0x10);
        wr16(a4 + 0xE, rd16(obj + 0xE));
        wr8(a4 + 0x20, 0xC8);
        a4 += 0x60;
    }
}

/* $042770. The beam, once shown (bit 7 of the first's +2), its eight objects at the boss's x,
 * down from $20 above the boss's y to TETRA_SINK in eighths. */
void TetrapodBeam(uint16_t obj)
{
    uint16_t a4 = obj + 0xBA0;
    if (!bit8(a4 + 2, 7)) return;
    uint16_t x = rd16(obj + 0x10);
    uint32_t y = rd32(obj + 0x14) - 0x200000;
    int32_t step = (int32_t)(y - ((uint32_t)rd16(TETRA_SINK) << 16)) >> 3;
    for (int i = 0; i < 8; i++) {
        wr16(a4 + 0x10, x);
        wr32(a4 + 0x14, y);
        y -= (uint32_t)step;
        a4 += 0x60;
    }
    reg_d2 = y;
}

/* ---- the frame's common parts ---- */

/* loc_422C0, part 1's angle twice TETRA_ANGLE2 less the body's (the high byte of d0 on the
 * way is a stale one, a swing limb's old +$58 or 0), no flash asked, no health left starts
 * the second phase, else under $3001 the first time (TETRA_PHASE 0) the fall (state $1E, the
 * flash flags 6, stopped), then the parts placed, the camera, a chunk list by the frames / 4,
 * the frames up, the tips' flips (parts 12 and 30 both ways, 18 and 24 none), the beam */
static void tetrapod_tail(uint16_t obj, uint32_t d0_stale)
{
    uint16_t d0 = (uint16_t)((d0_stale & 0xFF00) | rd8(TETRA_ANGLE2));
    d0 = (uint16_t)(d0 + d0 - rd16(obj + 0x56));
    wr16(obj + 0xB6, d0);
    if (!bit8(v_flashFlags, 2) && !bit8(v_flashFlags, 1)) {
        uint16_t health = rd16(v_bossHealth);
        if (!health) {
            TetrapodSecondPhase(obj);
            return;
        }
        if (!rd8(TETRA_PHASE) && !(health > 0x3000)) {
            wr8(TETRA_PHASE, 1);
            wr16(obj + 4, 0x1E);
            wr8(v_flashFlags, 6);
            wr32(obj + 0x18, 0);
            wr32(obj + 0x1C, 0);
        }
    }
    PentapodPlaceParts(obj);
    TetrapodCamera(obj);
    TetrapodChunks(rd16(ROOT_FRAMES) >> 2, TETRA_CHUNKS);
    wr16(ROOT_FRAMES, rd16(ROOT_FRAMES) + 1);
    wr16(obj + 0x48E, rd16(obj + 0x48E) | 0x1800);
    wr16(obj + 0x6CE, rd16(obj + 0x6CE) & 0xE7FF);
    wr16(obj + 0x90E, rd16(obj + 0x90E) & 0xE7FF);
    wr16(obj + 0xB4E, rd16(obj + 0xB4E) | 0x1800);
    TetrapodBeam(obj);
}

/* loc_42298, the four limbs placed for the swing (the fourth first), then the tail */
static void tetrapod_swing_limbs(uint16_t obj)
{
    tetrapod_swing_limb(obj, obj + 0x960);
    tetrapod_swing_limb(obj, obj + 0x2A0);
    tetrapod_swing_limb(obj, obj + 0x4E0);
    uint32_t d0 = tetrapod_swing_limb(obj, obj + 0x720);
    tetrapod_tail(obj, d0);
}

/* loc_423DA (in the tail), no health left, the timer stopped, both planes shaking 4, the
 * health $7FFF, TETRA_PHASE 0, state 0 (it starts over), the x speed 0 and the y speed -1,
 * then the swing limbs and the tail. */
void TetrapodSecondPhase(uint16_t obj)
{
    set8(v_timerStop, 0);
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, 4);
    wr16(v_bossHealth, 0x7FFF);
    wr8(TETRA_PHASE, 0);
    wr16(obj + 4, 0);
    wr32(obj + 0x18, 0);
    wr32(obj + 0x1C, 0xFFFF0000);
    tetrapod_swing_limbs(obj);
}

/* loc_41C28, the body stands on TETRA_LIMB, then the tail (d0's high byte 0) */
static void tetrapod_stand(uint16_t obj)
{
    uint16_t limb = (uint16_t)(obj + rom16(TETRA_LIMBS + rd16(TETRA_LIMB)));
    TetrapodStandOn(obj, limb);
    tetrapod_tail(obj, 0);
}

/* loc_41E2C, an attack at random from TETRA_PICK */
static void tetrapod_pick(uint16_t obj)
{
    uint32_t at = WeightedPick(TETRA_PICK);
    call_object(at + (uint32_t)(int32_t)(int16_t)rom16(at), obj);
}

/* loc_41B42, the walk's frame. The limbs' roots (parts 7, 13, 19, 25) face the way (13 and
 * 19 flipped facing the player's side, 7 and 25 the other). The stepping limb and the one
 * $14 on in the cycle take their poses (POSE_STEP_A, POSE_STEP_B) over the step's frames,
 * d6 the one past half. The frames out, the next step (by 4 round $E), its frames the speed,
 * the target, the player within $A0, +$4B counting, else when the standing limb's bit 2
 * matches the way's... differs, an attack at random, else +$4B 1 then down, then a shot. The
 * limb d6 (when not the standing one) becomes the standing one, its tip's art on, the old
 * one's off. Then the stand. */
static void tetrapod_frame(uint16_t obj)
{
    if (rd8(TETRA_WAY) & 0x80) {
        wr16(obj + 0x4EE, rd16(obj + 0x4EE) | 0x800);
        wr16(obj + 0x72E, rd16(obj + 0x72E) | 0x800);
        wr16(obj + 0x2AE, rd16(obj + 0x2AE) & 0xF7FF);
        wr16(obj + 0x96E, rd16(obj + 0x96E) & 0xF7FF);
    } else {
        wr16(obj + 0x2AE, rd16(obj + 0x2AE) | 0x800);
        wr16(obj + 0x96E, rd16(obj + 0x96E) | 0x800);
        wr16(obj + 0x4EE, rd16(obj + 0x4EE) & 0xF7FF);
        wr16(obj + 0x72E, rd16(obj + 0x72E) & 0xF7FF);
    }
    uint16_t d6 = 0xFFFF;
    TetrapodLimbStep(rd8(TETRA_STEP), rd8(TETRA_STEP_T), POSE_STEP_A, &d6, obj);
    TetrapodLimbStep((uint16_t)(rd8(TETRA_STEP) ^ 0x14), rd8(TETRA_STEP_T), POSE_STEP_B, &d6, obj);
    wr8(TETRA_STEP_T, (uint8_t)(rd8(TETRA_STEP_T) - 1));
    if (!rd8(TETRA_STEP_T)) {
        wr8(TETRA_STEP, (uint8_t)(rd8(TETRA_STEP) + 4));
        wr8(TETRA_STEP, rd8(TETRA_STEP) & 0xE);
        wr8(TETRA_STEP_T, rd8(TETRA_SPEED));
        uint16_t d0 = TetrapodTarget(obj);
        if (!(d0 > 0xA0)) {
            if (!rd8(obj + 0x4B)) {
                uint16_t limb = rd16(TETRA_LIMB) ^ 4;
                uint8_t d1 = (uint8_t)((rd8(TETRA_WAY) & 4) ^ (uint8_t)limb) & 4;
                if (d1) {
                    tetrapod_pick(obj);
                    return;
                }
                wr8(obj + 0x4B, 1);
            }
            wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
        }
        TetrapodShoot(obj);
    }
    if ((int16_t)d6 >= 0 && d6 != rd16(TETRA_LIMB)) {
        uint16_t limb = (uint16_t)(obj + rom16(TETRA_LIMBS + d6));
        wr32(limb + 0x1E8, TIP_ART_ON);
        uint16_t old = rd16(TETRA_LIMB);
        wr16(TETRA_LIMB, d6);
        limb = (uint16_t)(obj + rom16(TETRA_LIMBS + old));
        wr32(limb + 0x1E8, TIP_ART_OFF);
    }
    tetrapod_stand(obj);
}

/* ---- the states ---- */

/* $0418FC. Type $1C8, the boss. Every 16 frames the angle to the player (TETRA_ANGLE, every
 * $40th frame TETRA_ANGLE2 keeps the last). The flash colours reset, then its state (d7 is 4
 * on the way, read by nothing here). */
void Tetrapod(uint16_t obj)
{
    if (!(rd16(v_gameFrames) & 0xF)) {
        uint8_t angle = AngleByteTo(obj, PLAYER_OBJ);
        if (rd16(v_gameFrames) & 0x3F) wr8(TETRA_ANGLE2, angle);
        wr8(TETRA_ANGLE, angle);
    }
    FlashColoursDefault();
    BossStateRel(obj, TETRA_STATES);
}

/* $041984. State 0, TETRA_PHASE 0, every other object cleared, state 2, +$4B $80, the frames
 * and the standing limb 0, at ($1C0, $200). */
void TetrapodInit(uint16_t obj)
{
    wr8(TETRA_PHASE, 0);
    ClearObjectsBut(0x1C8, 0);
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr8(obj + 0x4B, 0x80);
    wr16(ROOT_FRAMES, 0);
    wr16(TETRA_LIMB, 0);
    wr32(obj + 0x10, 0x1C00000);
    wr32(obj + 0x14, 0x2000000);
}

/* $0419B8. State 2, once no job runs, state 4, the boxes, the flash list reset (d7 6), the
 * attribute $3300 and the parts built from TETRA_PARTS, the root's own first (its type kept
 * across), the beam, the tips' status bit 8, status $D00, every part at ($1C0, $1C0), moving
 * left at 1, the speed $18 and the step's frames, the way $FF, the body's angle $180, the
 * first chunks. */
void TetrapodBuild(uint16_t obj)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    ObjectsBoxes(TETRA_BOXES);
    FlashResetList();
    uint16_t type = rd16(obj);
    wr16(obj + 0xE, 0x3300);
    PentapodBuildParts(TETRA_PARTS, obj, obj);
    TetrapodBeamInit(obj);
    wr16(obj, type);
    wr16(obj + 0x482, rd16(obj + 0x482) | 0x100);
    wr16(obj + 0x6C2, rd16(obj + 0x6C2) | 0x100);
    wr16(obj + 0x902, rd16(obj + 0x902) | 0x100);
    wr16(obj + 0xB42, rd16(obj + 0xB42) | 0x100);
    wr16(obj + 2, 0xD00);
    uint16_t part = obj;
    uint16_t n = (uint16_t)(rd16(ROOT_PARTS) - 1);
    for (;;) {
        wr32(part + 0x10, 0x1C00000);
        wr32(part + 0x14, 0x1C00000);
        part += 0x60;
        if (n-- == 0) break;
    }
    wr32(obj + 0x18, 0xFFFF0000);
    wr8(TETRA_SPEED, 0x18);
    wr8(TETRA_STEP_T, rd8(TETRA_SPEED));
    wr8(TETRA_WAY, 0xFF);
    wr16(obj + 0x56, 0x180);
    DrawChunks(TETRA_FIRST);
}

/* $041AAA. State 4, once the stage's wait is over, the message 5 and state 6, the frame. */
void TetrapodMessage(uint16_t obj)
{
    if (!rd16(v_stageTimer)) {
        MessageStart(5);
        wr16(obj + 4, rd16(obj + 4) + 2);
    }
    tetrapod_frame(obj);
}

/* $041AC2. State 6, once the message's timer is over, the flash flags cleared and state 8,
 * the frame. */
void TetrapodMessageWait(uint16_t obj)
{
    if (!rd16(v_stageTimer)) {
        wr8(v_flashFlags, 0);
        wr16(obj + 4, rd16(obj + 4) + 2);
    }
    tetrapod_frame(obj);
}

/* loc_41AEA, state $A, the step and its frames restarted (the frames the speed), the target,
 * the stand */
static void tetrapod_walk_set(uint16_t obj)
{
    wr16(obj + 4, 0xA);
    wr16(TETRA_STEP, 0);
    wr8(TETRA_STEP_T, rd8(TETRA_SPEED));
    TetrapodTarget(obj);
    tetrapod_stand(obj);
}

/* loc_41ADE, the speed $10 and +$4B 0, then the walk set */
static void tetrapod_walk_again(uint16_t obj)
{
    wr8(TETRA_SPEED, 0x10);
    wr8(obj + 0x4B, 0);
    tetrapod_walk_set(obj);
}

/* $041AD4. State 8 (reached through TETRA_PICK too), +$4B 4, the walk set. */
void TetrapodWalkStart(uint16_t obj)
{
    wr8(obj + 0x4B, 4);
    tetrapod_walk_set(obj);
}

/* $041B02. State $A, the walk. The body's angle turns 1 a frame toward upright ($10 or -$10
 * by the way, over 2, plus $80), unless within 10 of y $F0 in the way's... the sign of
 * ($F0 - y) against the way, then the frame. */
void TetrapodWalk(uint16_t obj)
{
    uint16_t d2 = 0x10;
    uint16_t d0 = (uint16_t)(0xF0 - rd16(obj + 0x14));
    uint16_t d1 = (uint16_t)(rd8(TETRA_WAY) << 8);
    d1 ^= d0;
    if ((int16_t)d1 < 0) d2 = (uint16_t)-d2;
    if ((int16_t)d0 < 0) d0 = (uint16_t)-d0;
    if (d0 >= 0xA) {
        d2 = (uint16_t)(d2 + 0x100) >> 1;
        d0 = 1;
        d1 = rd16(obj + 0x56) >> 1;
        uint8_t diff = (uint8_t)(d2 - d1);
        d2 = (uint16_t)((d2 & 0xFF00) | diff);
        if (diff) {
            if (diff & 0x80) d0 = 0xFFFF;
            wr16(obj + 0x56, rd16(obj + 0x56) + d0);
        }
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    tetrapod_frame(obj);
}

/* loc_41EDE, the stepping limb takes the table a3's pose with the radius d2, its tip
 * hostile, the step's frames out, the next step, a step across bit 3 (the cycle's half)
 * clears it, moves the state on and takes $80 off the counter, the frames $20 */
static void tetrapod_limb_attack(uint16_t obj, uint32_t table, uint16_t radius)
{
    uint16_t d6 = 0;
    uint16_t limb = TetrapodLimbPose((uint16_t)(rd8(TETRA_STEP) ^ 0x14), rd8(TETRA_STEP_T), table, radius, &d6, obj);
    wr8(limb + 0x60 * 6 - 0x3F, rd8(limb + 0x60 * 6 - 0x3F) | 0x40);
    wr8(TETRA_STEP_T, (uint8_t)(rd8(TETRA_STEP_T) - 1));
    if (rd8(TETRA_STEP_T)) {
        tetrapod_stand(obj);
        return;
    }
    uint8_t d0 = rd8(TETRA_STEP);
    wr8(TETRA_STEP, (uint8_t)(d0 + 4));
    if ((rd8(TETRA_STEP) ^ d0) & 8) {
        wr8(TETRA_STEP, rd8(TETRA_STEP) ^ 8);
        wr16(obj + 4, rd16(obj + 4) + 2);
        wr16(v_bossCounter, rd16(v_bossCounter) - 0x80);
    }
    wr8(TETRA_STEP, rd8(TETRA_STEP) & 0xE);
    wr8(TETRA_STEP_T, 0x20);
    tetrapod_stand(obj);
}

/* $041EC8. State $C, the lunge (POSE_LUNGE, the radius TETRA_COUNT). */
void TetrapodLunge(uint16_t obj)
{
    reg_d2 = rd8(TETRA_COUNT);
    tetrapod_limb_attack(obj, POSE_LUNGE, rd8(TETRA_COUNT));
}

/* $041E8E. State $12, the retreat (POSE_RETREAT, the radius TETRA_COUNT). */
void TetrapodRetreat(uint16_t obj)
{
    reg_d2 = rd8(TETRA_COUNT);
    tetrapod_limb_attack(obj, POSE_RETREAT, rd8(TETRA_COUNT));
}

/* $041ED6. States $E and $14, the limbs settle (POSE_REST, the radius $20). */
void TetrapodLimbsSettle(uint16_t obj)
{
    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0x20;
    tetrapod_limb_attack(obj, POSE_REST, 0x20);
}

/* $041E9C (reached through TETRA_PICK). The lunge begins, state $C, the step's low bits
 * cleared, $20 frames, the way turned round, the stepping limb's root flipped. */
void TetrapodLungeStart(uint16_t obj)
{
    wr16(obj + 4, 0xC);
    wr8(TETRA_STEP, rd8(TETRA_STEP) & 8);
    wr8(TETRA_STEP_T, 0x20);
    wr8(TETRA_WAY, (uint8_t)~rd8(TETRA_WAY));
    uint16_t index, d1;
    uint16_t limb = TetrapodLimbSelect((uint16_t)(rd8(TETRA_STEP) ^ 0x14), obj, &index, &d1);
    wr16(limb + 0xE, rd16(limb + 0xE) ^ 0x800);
    tetrapod_stand(obj);
}

/* $041E74 (reached through TETRA_PICK). The retreat begins, state $12, the step's low bits
 * cleared, $20 frames, the way turned round. */
void TetrapodRetreatStart(uint16_t obj)
{
    wr16(obj + 4, 0x12);
    wr8(TETRA_STEP, rd8(TETRA_STEP) & 8);
    wr8(TETRA_STEP_T, 0x20);
    wr8(TETRA_WAY, (uint8_t)~rd8(TETRA_WAY));
    tetrapod_stand(obj);
}

/* $041E52. State $18, the turn. The target, the body's angle turns by twice the way's byte
 * plus 1 (1 or -1) for +$4B frames (the walk's frame each), then a shot and the walk again. */
void TetrapodTurn(uint16_t obj)
{
    TetrapodTarget(obj);
    int16_t step = (int16_t)(int8_t)rd8(TETRA_WAY);
    step = (int16_t)(step + step + 1);
    wr16(obj + 0x56, (uint16_t)(rd16(obj + 0x56) + (uint16_t)step));
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    if (rd8(obj + 0x4B)) {
        tetrapod_frame(obj);
        return;
    }
    TetrapodShootNow(obj);
    tetrapod_walk_again(obj);
}

/* $041E46 (reached through TETRA_PICK). The turn begins, state $18 for $40 frames, then
 * TetrapodTurn. */
void TetrapodTurnStart(uint16_t obj)
{
    wr16(obj + 4, 0x18);
    wr8(obj + 0x4B, 0x40);
    TetrapodTurn(obj);
}

/* $041F6A. State $1C, the counter fills 2 a frame to $1E0, then the walk again, till then
 * each limb (poses 0, 8, $10, $18 of POSE_REST) rests with the radius $30. */
void TetrapodRecover(uint16_t obj)
{
    wr16(v_bossCounter, rd16(v_bossCounter) + 2);
    if ((int16_t)rd16(v_bossCounter) >= 0x1E0) {
        tetrapod_walk_again(obj);
        return;
    }
    uint16_t d6 = 0;
    uint16_t pose = 0;
    for (int i = 0; i < 4; i++) {
        TetrapodLimbPose(pose, rd8(TETRA_STEP_T), POSE_REST, 0x30, &d6, obj);
        pose += 8;
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | 0x30;
    tetrapod_stand(obj);
}

/* loc_4200A, state $1A, +$4B 0, the swing 4, the swing limbs and the tail */
static void tetrapod_swing_start(uint16_t obj)
{
    wr16(obj + 4, 0x1A);
    wr8(obj + 0x4B, 0);
    wr16(TETRA_SWING, 4);
    tetrapod_swing_limbs(obj);
}

/* $041F2E. States $10 and $16, the rest. The tips harmless, the counter over $C0, the walk
 * again, or once fallen the swing, else state $1C with +$4B $C0 and its first frame. */
void TetrapodRest(uint16_t obj)
{
    wr8(obj + 0x4A1, rd8(obj + 0x4A1) & 0xBF);
    wr8(obj + 0x6E1, rd8(obj + 0x6E1) & 0xBF);
    wr8(obj + 0x921, rd8(obj + 0x921) & 0xBF);
    wr8(obj + 0xB61, rd8(obj + 0xB61) & 0xBF);
    if ((int16_t)rd16(v_bossCounter) > 0xC0) {
        if (rd8(TETRA_PHASE)) tetrapod_swing_start(obj);
        else tetrapod_walk_again(obj);
        return;
    }
    wr8(obj + 0x4B, 0xC0);
    wr16(obj + 4, 0x1C);
    TetrapodRecover(obj);
}

/* $04205E. State $1A, the swing. TETRA_SWING moves 1 a frame (up while bit 8 of the frame
 * count is set) between -$70 and $70, the x speed 4 times the cosine of TETRA_ANGLE, the y
 * speed -1 when 0 or at y $160 going down, 1 above y $C0 going up, the limbs' reach toward
 * the swing, their radii toward its magnitude / 4 + $20, the body's angle by its eighth. */
void TetrapodSwing(uint16_t obj)
{
    uint16_t d1 = 1;
    if (!bit8(v_gameFrames, 0)) d1 = 0xFFFF;
    wr16(TETRA_SWING, rd16(TETRA_SWING) + d1);
    d1 = 0x70;
    uint16_t d2 = 0x70;
    uint16_t d0 = rd16(TETRA_SWING);
    if ((int16_t)d0 < 0) {
        d0 = (uint16_t)-d0;
        d1 = (uint16_t)-d1;
    }
    if (d0 >= d2) wr16(TETRA_SWING, d1);
    uint16_t at = (uint16_t)(rd8(TETRA_ANGLE) << 1) & 0x1FE;
    int32_t vx = (int16_t)rom16(SINE - 0x80 + at);
    d2 = 2;
    wr32(obj + 0x18, (uint32_t)(vx << 2));
    uint16_t y = rd16(obj + 0x14);
    int32_t vy = (int32_t)rd32(obj + 0x1C);
    if (!vy) {
        wr32(obj + 0x1C, 0xFFFF0000);
    } else if (vy > 0) {
        if (!(y < 0x160)) wr32(obj + 0x1C, 0xFFFF0000);
    } else if (!(y > 0xC0)) {
        wr32(obj + 0x1C, 0x10000);
    }
    TetrapodReachAll(obj, rd16(TETRA_SWING));
    d2 = rd16(TETRA_SWING);
    if ((int16_t)d2 < 0) d2 = (uint16_t)-d2;
    d2 = (uint16_t)((d2 >> 2) + 0x20);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d2;
    TetrapodRadii(obj, d2);
    wr16(obj + 0x56, (uint16_t)(rd16(obj + 0x56) + (uint16_t)((int16_t)rd16(TETRA_SWING) >> 3)));
    tetrapod_swing_limbs(obj);
}

/* $042150. State $1E, the fall, $400 of gravity, debris within ($20, $20), from y $1C0
 * state $20 for $20 frames, the y speed 0, the tips hostile (bit 6 of +$21, bit 4 of +$23). */
void TetrapodDefeatFall(uint16_t obj)
{
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x400);
    PentapodDebris(obj, 0x200020);
    if (rd16(obj + 0x14) < 0x1C0) {
        tetrapod_tail(obj, 0);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr8(obj + 0x4B, 0x20);
    wr32(obj + 0x1C, 0);
    wr8(obj + 0x4A1, rd8(obj + 0x4A1) | 0x40);
    wr8(obj + 0x4A3, rd8(obj + 0x4A3) | 0x10);
    wr8(obj + 0x6E1, rd8(obj + 0x6E1) | 0x40);
    wr8(obj + 0x6E3, rd8(obj + 0x6E3) | 0x10);
    wr8(obj + 0x921, rd8(obj + 0x921) | 0x40);
    wr8(obj + 0x923, rd8(obj + 0x923) | 0x10);
    wr8(obj + 0xB61, rd8(obj + 0xB61) | 0x40);
    wr8(obj + 0xB63, rd8(obj + 0xB63) | 0x10);
    tetrapod_tail(obj, 0);
}

/* $0421B0. State $20, debris within ($40, $40) for +$4B frames, then state $22, the beam's
 * sink from the boss's y over 0 frames, its eight objects at that y and shown (bit 15). */
void TetrapodDefeatWait(uint16_t obj)
{
    PentapodDebris(obj, 0x400040);
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    if (rd8(obj + 0x4B)) {
        tetrapod_tail(obj, 0);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(TETRA_SINK, rd16(obj + 0x14));
    wr16(TETRA_SINK_T, 0);
    uint16_t a4 = obj + 0xBA0;
    for (int i = 0; i < 8; i++) {
        wr16(a4 + 0x14, rd16(obj + 0x14));
        wr16(a4 + 2, rd16(a4 + 2) | 0x8000);
        a4 += 0x60;
    }
    tetrapod_tail(obj, 0);
}

/* $0421F2. State $22, debris within ($40, $40), the sink's frames up and its y up by their
 * quarter, at y $80 or above, state $24 for $20 frames. */
void TetrapodDefeatSink(uint16_t obj)
{
    PentapodDebris(obj, 0x400040);
    wr16(TETRA_SINK_T, rd16(TETRA_SINK_T) + 1);
    uint16_t d0 = rd16(TETRA_SINK_T) >> 2;
    wr16(TETRA_SINK, rd16(TETRA_SINK) - d0);
    if (rd16(TETRA_SINK) > 0x80) {
        tetrapod_tail(obj, 0);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr8(obj + 0x4B, 0x20);
    tetrapod_tail(obj, 0);
}

/* $042224. State $24, +$4B frames, then the flash flags cleared and the rest (TetrapodRest). */
void TetrapodDefeatEnd(uint16_t obj)
{
    wr8(obj + 0x4B, (uint8_t)(rd8(obj + 0x4B) - 1));
    if (rd8(obj + 0x4B)) {
        tetrapod_tail(obj, 0);
        return;
    }
    wr8(v_flashFlags, 0);
    TetrapodRest(obj);
}
