/* Xi-Tiger (type $114), the boss of stage 6, a metasprite of 24 parts after the boss's slot
 * whose joints' angles ($9400, 16 longs) are tweened between poses by the scripts at
 * $3E3D2-$3E478, and the camera's plane B following it. Alien Soldier's instructions, routine
 * by routine. */
#include "game.h"

#define TIGER_STATES    0x03D888u   /* the state table, offsets from $3D8B2 */
#define TIGER_POSES     0x03E492u   /* the poses the scripts point into */
#define TIGER_REST      0x034DA6u   /* the pose the joints' angles are measured from */
#define JOINTS          0x9400u     /* 16 longs, a joint's angle (the high word) and its step */
#define FLANK_MAPS      0x03E16Cu   /* the two flanks' mappings, four by their angle, by side */
#define BOSS_PHASE      0x821Eu     /* word, 2 while the boss fights (stage 6's lightning reads it) */
#define CAM_BOUNCE      0xA960u     /* word, negative while the camera drops back (stage 6's flow) */
#define CAM_BOUNCE_SPEED 0xA91Cu    /* long, that drop's speed */
#define TIGER_FLAG      0x8246u     /* word, 2 while the boss idles */
#define DEBRIS_TIMER    0x809Eu     /* word, frames to the next debris' sound */

/* ---- the metasprite's shared code (the enemies' range) ---- */

/* (loc_348AA, reached by jmp, d3, a0, a1, a2, d7 + 1 joints) The joints' steps toward the pose at
 * `pose` from the rest pose, (the pose's byte - the rest's) - (the angle's high byte - the
 * rest's), each as a byte, times $100 over `frames`. */
void JointSteps(uint16_t frames, uint32_t pose, uint32_t rest, uint16_t joints, uint16_t count)
{
    for (int k = 0; k <= count; k++) {
        uint16_t d0 = (uint16_t)((rom8(pose + k) - rom8(rest + k)) & 0xFF);
        uint16_t d1 = (uint16_t)((((int16_t)rd16(joints) >> 8) - rom8(rest + k)) & 0xFF);
        int32_t diff = (int32_t)(int16_t)(d0 - d1);
        wr16(joints + 2, (uint16_t)((diff << 8) / (int16_t)frames));
        joints += 4;
    }
}

/* (loc_348CC, reached by jmp) The sixteen joints set from the bytes at `layout`, their steps 0. */
static void JointsSet(uint32_t layout, uint16_t joints)
{
    for (int k = 0; k < 16; k++) {
        wr16(joints, (uint16_t)(rom8(layout + k) << 8));
        wr16(joints + 2, 0);
        joints += 4;
    }
}

/* (loc_35614, reached by jmp) Plane B's camera kept to x -$150..$7F and y $E0..$1CF (or y
 * under -$30), off them its x goes to -$150. Shared with stage 6's boss (enemies_stomper.c). */
void CameraBClamp(void)
{
    /* charged by instruction (the fit was 132), off the box, the move.w and rts 32 */
    uint16_t x = rd16(v_camBX), y = rd16(v_camBY);
    uint32_t c = 12 + 16;                                 /* tst.w, cmpi.w */
    if ((int16_t)x < 0) {
        c += 10;
        if ((int16_t)(x - 0xFEB0) < 0) { wr16(v_camBX, 0xFEB0); cpu_charge_insn(c + 10 + 32); return; }
        c += 8;
    } else if (c += 8, (int16_t)(x - 0x80) >= 0) {
        wr16(v_camBX, 0xFEB0);
        cpu_charge_insn(c + 10 + 32);
        return;
    } else c += 8 + 10;
    c += 12 + 16;
    if ((int16_t)y < 0) {
        c += 10;
        if ((int16_t)(y - 0xFFD0) < 0) { wr16(v_camBX, 0xFEB0); cpu_charge_insn(c + 10 + 32); }
        else cpu_charge_insn(c + 8 + 16);
        return;
    }
    c += 8;
    if ((int16_t)(y - 0xE0) < 0) { wr16(v_camBX, 0xFEB0); cpu_charge_insn(c + 10 + 32); return; }
    c += 8 + 16;
    if ((int16_t)(y - 0x1D0) >= 0) { wr16(v_camBX, 0xFEB0); cpu_charge_insn(c + 10 + 32); return; }
    cpu_charge_insn(c + 8 + 16);
}

/* ---- the boss's helpers ---- */

/* $03E076. The parts' bit 3 by the side faced (+$54), set on +$6E, +$2AE, +$5AE and clear on
 * +$CE, +$7EE when facing right, the other way round when not. */
void TigerSides(uint16_t obj)
{
    if (rd16(obj + 0x54)) {
        set8(obj + 0x6E, 3); set8(obj + 0x2AE, 3); set8(obj + 0x5AE, 3);
        clr8(obj + 0xCE, 3); clr8(obj + 0x7EE, 3);
    } else {
        clr8(obj + 0x6E, 3); clr8(obj + 0x2AE, 3); clr8(obj + 0x5AE, 3);
        set8(obj + 0xCE, 3); set8(obj + 0x7EE, 3);
    }
}

/* $03E062. Faces the player (+$54 $100 when the player is to the left), the parts' bits with
 * it, the distance to the player left in d0. */
uint16_t TigerFace(uint16_t obj)
{
    uint16_t dx, dy;
    uint32_t one;
    wr16(obj + 0x54, 0);
    uint16_t dist = PlayerDistance(obj, &dx, &dy, &one);
    if ((int16_t)dx < 0) wr16(obj + 0x54, 0x100);
    TigerSides(obj);
    return dist;
}

/* $03E0DC. The mapping at +$68 by bit 3 of the frame count, $EBA2C set, $EBA4A clear. */
void TigerMapByFrame(uint16_t obj)
{
    wr32(obj + 0x68, 0xEBA2C);
    if (bit8(v_gameFrames + 1, 3)) return;
    wr32(obj + 0x68, 0xEBA4A);
}

/* $03E134. A flank (the slot a0), its mapping from the sum of its angle and the boss's (+$56),
 * $20 on, by quarters, from the four at `which` ($10, the second four), past $100 its
 * attribute's bits $1800 flipped, and $800 when the boss faces right. */
void TigerFlank(uint16_t which, uint16_t slot, uint16_t obj)
{
    /* charged by instruction (the fit was 172), 132 and the two tests */
    uint32_t c = 12 + 12 + 8 + 8 + 8 + 12 + 14 + 8 + 4 + 30 + 16;
    uint16_t a = (uint16_t)((rd16(slot + 0x56) + rd16(obj + 0x56) + 0x20) & 0x1FE);
    if ((int16_t)(a - 0x100) >= 0) { wr16(slot + 0xE, rd16(slot + 0xE) ^ 0x1800); c += 8 + 20; } else c += 10;
    if (rd16(obj + 0x54)) { wr16(slot + 0xE, rd16(slot + 0xE) ^ 0x800); c += 8 + 20; } else c += 10;
    cpu_charge_insn(c);
    a = (uint16_t)(((int16_t)a >> 4) & 0xC);
    a += which;
    wr32(slot + 8, rom32(FLANK_MAPS + a));
}

/* $03E0F6. The two flanks ($C860, $CA40), their attributes $CA80 or $C280 and their mapping
 * sets by +$1DE and +$1DC. */
void TigerFlanks(uint16_t obj)
{
    /* charged by instruction, paid before each TigerFlank (the fit was 72 on entry, 76 on
     * leaving, the second is run into, its rts this routine's) */
    uint16_t which = 0;
    uint32_t c = 8 + 16 + 8 + 12;
    wr16(0xC860 + 0xE, 0xCA80);
    if (rd16(obj + 0x1DE)) {
        wr16(0xC860 + 0xE, 0xC280);
        which = 0x10;
        c += 8 + 16 + 8;
    } else c += 10;
    cpu_charge_insn(c + 18);
    TigerFlank(which, 0xC860, obj);
    which = 0x10;
    c = 8 + 16 + 8 + 12;
    wr16(0xCA40 + 0xE, 0xC280);
    if (rd16(obj + 0x1DC)) {
        wr16(0xCA40 + 0xE, 0xCA80);
        which = 0;
        c += 8 + 16 + 8;
    } else c += 10;
    cpu_charge_insn(c);
    TigerFlank(which, 0xCA40, obj);
}

/* $03E198. Plane B's camera y, the boss's y and $50, then clamped. */
void TigerCameraBY(uint16_t obj)
{
    /* charged by instruction, before its jmp (the fit was 176, CameraBClamp's time with it) */
    wr16(v_camBY, rd16(obj + 0x14) + 0x50);
    cpu_charge_insn(12 + 8 + 12 + 12);
    CameraBClamp();
}

/* $03E18C. Plane B's camera x, $C0 less the boss's x, then its y. */
void TigerCameraB(uint16_t obj)
{
    /* charged by instruction (the fit was 34), then TigerCameraBY's */
    wr16(v_camBX, (uint16_t)(0xC0 - rd16(obj + 0x10)));
    cpu_charge_insn(8 + 12 + 12);
    TigerCameraBY(obj);
}

/* $03E050. The parts placed (sub_343CE, 24), the camera and the flanks. */
void TigerPlace(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 24 on entry, 52 on leaving) */
    cpu_charge_insn(4 + 20);
    MetaUpdate(obj, 23);
    cpu_charge_insn(18);
    TigerCameraB(obj);
    cpu_charge_insn(18);
    TigerFlanks(obj);
    cpu_charge_insn(16);
}

/* $03E1AA. The palette's 64 colours tinted to half of +6, with $E000. */
void TigerTint(uint16_t obj)
{
    TintColours((uint16_t)((int16_t)rd16(obj + 6) >> 1), 63, 0xE000, v_palette);
}

/* (loc_3E1C0) The defeat's puff, debris (SpawnDebrisTimed, the effect $2ABF0) in front at
 * random about the boss (x -$20..$1F, y -$10..$2F), rising $FFFD.rrrr, x at 4 times the random
 * word. */
static void TigerDefeatPuff(uint16_t obj)
{
    uint32_t slot, list;
    if (!SpawnDebrisTimed(&slot, &list)) return;
    SpawnEffectA4((uint16_t)slot, 0x2ABF0);
    uint16_t s = (uint16_t)slot;
    wr8(s + 0x20, 0);
    wr16(s + 0x1C, 0xFFFD);
    wr16(s + 0x1E, rd16(v_random + 2));
    wr16(s + 0x10, (uint16_t)((rd8(v_random) & 0x3F) - 0x20 + rd16(obj + 0x10)));
    wr16(s + 0x14, (uint16_t)((rd8(v_random + 1) & 0x3F) - 0x10 + rd16(obj + 0x14)));
    wr32(s + 0x18, (uint32_t)((int32_t)(int16_t)rd16(v_random) << 2));
}

/* $03E3B0. The joints' steps to the pose at `pose` over `frames` (+$C). */
void TigerPoseSet(uint16_t frames, uint32_t pose, uint16_t obj)
{
    wr16(obj + 0xC, frames);
    JointSteps(frames, pose, TIGER_REST, JOINTS, 15);
}

/* $03E3C6. The joints set from the layout at a0. */
void TigerLayout(uint32_t layout)
{
    JointsSet(layout, JOINTS);
}

/* $03E21C. The script at `script` (+$58 its cursor, +$C the pose's frames left), when the
 * frames run out, the next entry, $80 xx a sound, $FFFE the end (the cursor $FFFE), $FFFF back
 * to the start (+$A 0), else a word (its high byte added to the frames, its low byte the pose's
 * frames) and the pose's offset from $3E492, +$A and +$29C up, +$17E down. Then a frame off
 * and the joints stepped (sub_348DC), and the parts' angles (+$B6, +$116, ..., +$956) from the
 * joints' high bytes, doubled, the arms' and legs' added along. */
void TigerAnimate(uint32_t script, uint16_t obj)
{
    wr16(obj + 0x29C, 0);
    if ((int16_t)rd16(obj + 0xC) < 0) {
        for (;;) {
            uint16_t at = rd16(obj + 0x58);
            if ((int16_t)at < 0) goto angles;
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
                wr16(obj + 0xA, 0);
                continue;
            }
            wr16(v_scratch, entry);
            uint32_t pose = TIGER_POSES + (uint32_t)(int32_t)(int16_t)rom16(script + at + 2);
            TigerPoseSet(entry & 0xFF, pose, obj);
            wr16(obj + 0xC, rd16(obj + 0xC) + (uint16_t)(int16_t)(int8_t)rd8(v_scratch));
            wr16(obj + 0x58, rd16(obj + 0x58) + 4);
            wr16(obj + 0xA, rd16(obj + 0xA) + 1);
            wr16(obj + 0x29C, rd16(obj + 0x29C) + 1);
            wr16(obj + 0x17E, rd16(obj + 0x17E) - 1);
            if ((int16_t)rd16(obj + 0xC) < 0) goto angles;
            break;
        }
    }
    wr16(obj + 0xC, rd16(obj + 0xC) - 1);
    AnglesStep(JOINTS, 15);
angles:;
    /* d0, d1 as the 68k has them, a byte moved into the low byte of the last value */
    uint16_t d0, d1, d6;
    d0 = (uint16_t)(rd8(JOINTS) << 1) & 0x1FE;
    wr16(obj + 0xB6, d0);
    d6 = (uint16_t)(rd8(JOINTS + 0x3C) << 1);
    d0 = (uint16_t)(d6 + 0x80) & 0x1FE;
    wr16(obj + 0x4D6, d0);
    d0 = (uint16_t)(((d0 & 0xFF00) | rd8(JOINTS + 4)) << 1) & 0x1FE;
    wr16(obj + 0x116, d0);
    d0 = (uint16_t)(((d0 & 0xFF00) | rd8(JOINTS + 8)) << 1) & 0x1FE;
    wr16(obj + 0x176, d0);
    wr16(obj + 0x1D6, d0);
    d1 = (uint16_t)((uint16_t)(rd8(JOINTS + 0xC) << 1) + d0) & 0x1FE;
    wr16(obj + 0x236, d1);
    wr16(obj + 0x296, d1);
    d1 = (uint16_t)((uint16_t)(((d1 & 0xFF00) | rd8(JOINTS + 0x10)) << 1) + d6) & 0x1FE;
    wr16(obj + 0x536, d1);
    d0 = (uint16_t)(((d0 & 0xFF00) | rd8(JOINTS + 0x14)) << 1);   /* (and.w d7,d1, d0 unmasked) */
    wr16(obj + 0x596, d0);
    wr16(obj + 0x5F6, d0);
    d1 = (uint16_t)((uint16_t)(((d1 & 0xFF00) | rd8(JOINTS + 0x18)) << 1) + d0) & 0x1FE;
    wr16(obj + 0x656, d1);
    wr16(obj + 0x6B6, d1);
    d0 = (uint16_t)((uint16_t)(((d0 & 0xFF00) | rd8(JOINTS + 0x1C)) << 1) + d1) & 0x1FE;
    wr16(obj + 0x716, d0);
    d0 = (uint16_t)(((d0 & 0xFF00) | rd8(JOINTS + 0x20)) << 1) & 0x1FE;
    wr16(obj + 0x2F6, d0);
    d0 = (uint16_t)(((d0 & 0xFF00) | rd8(JOINTS + 0x24)) << 1) & 0x1FE;
    wr16(obj + 0x356, d0);
    wr16(obj + 0x3B6, d0);
    d1 = (uint16_t)((uint16_t)(((d1 & 0xFF00) | rd8(JOINTS + 0x28)) << 1) + d0) & 0x1FE;
    wr16(obj + 0x416, d1);
    wr16(obj + 0x476, d1);
    d1 = (uint16_t)((uint16_t)(((d1 & 0xFF00) | rd8(JOINTS + 0x2C)) << 1) + d6) & 0x1FE;
    wr16(obj + 0x776, d1);
    d0 = (uint16_t)(((d0 & 0xFF00) | rd8(JOINTS + 0x30)) << 1);   /* (and.w d7,d1 again) */
    wr16(obj + 0x7D6, d0);
    wr16(obj + 0x836, d0);
    d1 = (uint16_t)((uint16_t)(((d1 & 0xFF00) | rd8(JOINTS + 0x34)) << 1) + d0) & 0x1FE;
    wr16(obj + 0x896, d1);
    wr16(obj + 0x8F6, d1);
    d0 = (uint16_t)((uint16_t)(((d0 & 0xFF00) | rd8(JOINTS + 0x38)) << 1) + d1) & 0x1FE;
    wr16(obj + 0x956, d0);
}

/* ---- the boss ---- */

/* $03D814. Type $114, past state 0 and once started (+8), beaten (health 0, no flash under
 * way) it stops the timer, flashes, makes every object harmless, sets the sound countdown and
 * the phase -1 and starts its defeat, else the default flash, +$BC its x on the map and +$23C
 * the floor ($13E below the camera). Then its state (the table at $3D888). */
void XiTiger(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 136 on entry, 120 on leaving),
     * the state's jump, move.w 12, movea.w (pc,d0) 14, adda.l 16, jmp (a0) 8 */
    uint32_t c = 12;
    if (!rd16(obj + 4)) c += 10;
    else if (c += 12 + 12, !rd16(obj + 8)) c += 10;
    else {
        c += 8 + 16;
        uint32_t d = 0;
        if (bit8(v_flashFlags, 2)) d = 10;
        else if (c += 8 + 16, bit8(v_flashFlags, 1)) d = 10;
        else if (c += 8 + 12, rd16(v_bossHealth)) d = 10;
        if (!d) {
            set8(v_timerStop, 0);
            wr8(v_flashFlags, 2);
            cpu_charge_insn(c + 8 + 20 + 16 + 20);
            ObjectsHarmless();
            wr8(v_soundCountdown, 1);
            wr16(BOSS_PHASE, 0xFFFF);
            cpu_charge_insn(16 + 16 + 10);
            TigerDefeatStart(obj);
            return;
        }
        cpu_charge_insn(c + d + 20);
        FlashColoursDefault();
        wr16(obj + 0xBC, rd16(v_camX) + rd16(obj + 0x10));
        wr16(obj + 0x23C, (uint16_t)(0x13E + rd16(v_camY)));
        c = 12 + 12 + 12 + 8 + 12 + 12;
    }
    cpu_charge_insn(c + 12 + 14 + 16 + 8);
    BossState(obj, TIGER_STATES, 0x03D8B2);
}

/* $03D8B2. State 0, the phase 2, every object but the boss cleared, started (+8). */
void TigerClear(uint16_t obj)
{
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(BOSS_PHASE, 2);
    ClearObjectsBut(0x114, 0);
    wr16(obj + 8, rd16(obj + 8) + 1);
}

/* (loc_3DA64) The entering script, then the parts placed. */
static void TigerAnimateEnter(uint16_t obj)
{
    TigerAnimate(0x03E478, obj);
    TigerPlace(obj);
}

/* (loc_3DA86) The idle script, then the parts placed. */
static void TigerAnimateIdle(uint16_t obj)
{
    TigerAnimate(0x03E3D2, obj);
    TigerPlace(obj);
}

/* $03D8CE. State 2, once no job runs, the 24 parts made (sub_343EE, the lists at $34CF6,
 * $34D5A, $34D74), the boss's own words, its boxes ($1BBCE), the two flanks' attributes and
 * mappings, the plane's rows at $22C0 (10 by 16 words) $80 lower, the chunks at $3D9BE drawn,
 * the sides, the joints from the layout at $3E502, state 6. */
void TigerStart(uint16_t obj)
{
    if ((int16_t)rd16(v_jobKind) < 0) return;
    wr16(v_scratch, 0x8280);
    MetaBuildRoot(obj, 24, 0x34CF6, 0x34D5A, 0x34D74, obj);   /* (a4, the object itself) */
    set8(obj + 2, 0);
    set8(obj + 0x6C2, 0);
    set8(obj + 0x902, 0);
    set8(obj + 0x482, 0);
    set8(obj + 0x482, 3);
    wr16(obj + 4, rd16(obj + 4) + 4);
    wr16(obj, 0x114);
    wr16(obj + 2, 0xD00);
    wr16(obj + 0x54, 0);
    wr16(obj + 0x56, 0);
    ObjectsBoxes(0x1BBCE);
    wr16(obj + 0x242, 0xC000);
    wr16(obj + 0x422, 0xC000);
    wr32(obj + 0x248, 0xEBA68);
    wr32(obj + 0x428, 0xEBA68);
    wr16(obj + 0x266, 0x2C);
    clr8(obj + 0x48E, 7);
    uint16_t at = 0x22C0;
    for (int row = 0; row < 10; row++) {
        for (int k = 0; k < 16; k++) {
            uint16_t w = rd16(at);
            if (w) wr16(at, w - 0x80);
            at += 2;
        }
    }
    DrawChunks(0x3D9BE);
    TigerSides(obj);
    wr16(obj + 0x48, 0xCAA0);
    wr16(obj + 0x4A, 0xCF20);
    wr16(obj + 0x490, 0xE0);
    wr16(obj + 0x914, rd16(obj + 0x23C));
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    TigerLayout(0x03E502);
    TigerAnimateEnter(obj);
}

/* $03D9D0. State 4, falling ($4000 a frame, the script $3E456), on the floor (+$914 at
 * +$23C) both planes shaken by 6, the camera dropped (-$C000, the bounce on), sound $A1, the
 * landing script. */
void TigerDrop(uint16_t obj)
{
    wr16(obj + 0x1DC, 0);
    wr16(obj + 0x1DE, 0);
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x4000);
    if ((int32_t)rd32(obj + 0x1C) < 0 || (int16_t)(rd16(obj + 0x914) - rd16(obj + 0x23C)) < 0) {
        TigerAnimate(0x03E456, obj);
        TigerPlace(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(v_shakeLevelA, 6);
    wr16(v_shakeLevelB, 6);
    wr32(CAM_BOUNCE_SPEED, 0xC000);
    wr16(CAM_BOUNCE, 0xFFFF);
    QueueSoundUnless2(0xA1);
    wr16(obj + 0x914, rd16(obj + 0x23C));
    wr16(obj + 0x4A, 0xCF20);
    wr32(obj + 0x1C, 0);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    TigerAnimateEnter(obj);
}

/* $03DA3E. State 6, the landing script to its end, then idle (the flanks' sets up, +$17E 0). */
void TigerLand(uint16_t obj)
{
    if ((int16_t)rd16(obj + 0x58) >= 0) {
        TigerAnimateEnter(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr32(obj + 0x498, 0);
    wr16(obj + 0x17E, 0);
    wr16(obj + 0x1DC, rd16(obj + 0x1DC) + 1);
    wr16(obj + 0x1DE, rd16(obj + 0x1DE) + 1);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    TigerAnimateIdle(obj);
}

/* $03DA72. State 8, idling until +$17E reaches -4, then the message 5. */
void TigerRoar(uint16_t obj)
{
    if (rd16(obj + 0x17E) == 0xFFFC) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        MessageStart(5);
    }
    TigerAnimateIdle(obj);
}

/* (loc_3DB10) The idle, state $C, +$17E $C, the mapping $EBA2C, bit 6 of +$261 clear, the
 * limbs' slots $CAA0 and $CF20, the floor, both flanks' sets 1, then this frame's idling. */
static void TigerIdleStart(uint16_t obj)
{
    wr16(obj + 4, 0xC);
    wr16(obj + 0x17E, 0xC);
    wr32(obj + 0x68, 0xEBA2C);
    clr8(obj + 0x261, 6);
    wr16(obj + 0x48, 0xCAA0);
    wr16(obj + 0x4A, 0xCF20);
    wr16(obj + 0x914, rd16(obj + 0x23C));
    wr16(obj + 0x1DC, 1);
    wr16(obj + 0x1DE, 1);
    TigerIdle(obj);
}

/* (loc_3DB06) The idle from a script's start (+$58 0, +$C -1). */
static void TigerIdleReset(uint16_t obj)
{
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    TigerIdleStart(obj);
}

/* $03DA94. State $A, idling while the stage timer runs, then the flash off, the camera's
 * limit $40 further, the idle. */
void TigerWaitTimer(uint16_t obj)
{
    if (rd16(v_stageTimer)) {
        TigerAnimateIdle(obj);
        return;
    }
    wr8(v_flashFlags, 0);
    wr16(v_camMaxX, rd16(v_camMaxX) + 0x40);
    TigerIdleStart(obj);
}

/* (loc_3DBA6) The charge, state $10, the mapping $EBA2C, the script's start, the limbs' slots
 * $CAA0 and $CCE0, +$6D4 the floor, the flanks' sets 0 and 1, +$17E 3, facing the player. */
static void TigerChargeStart(uint16_t obj)
{
    wr16(obj + 4, 0x10);
    wr32(obj + 0x68, 0xEBA2C);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0x48, 0xCAA0);
    wr16(obj + 0x4A, 0xCCE0);
    wr16(obj + 0x6D4, rd16(obj + 0x23C));
    wr16(obj + 0x1DC, 0);
    wr16(obj + 0x1DE, 1);
    wr16(obj + 0x17E, 3);
    TigerFace(obj);
    TigerChargeWind(obj);
}

/* (loc_3DC7A) The pounce, state $E, the script's start, the limbs' slots $CAA0 and $CCE0,
 * +$6D4 the floor, the flanks' sets 1 and 0. */
static void TigerPounceStart(uint16_t obj)
{
    wr16(obj + 4, 0xE);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0x48, 0xCAA0);
    wr16(obj + 0x4A, 0xCCE0);
    wr16(obj + 0x6D4, rd16(obj + 0x23C));
    wr16(obj + 0x1DC, 1);
    wr16(obj + 0x1DE, 0);
    TigerPounceWait(obj);
}

/* (loc_3DD56) The leap, state $14, +$17E 0, the script's start, the mapping $EBA2C, the
 * limbs' slots $CAA0 and $CF20, the floor, the flanks' sets 0. */
static void TigerLeapStart(uint16_t obj)
{
    wr16(obj + 4, 0x14);
    wr16(obj + 0x17E, 0);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr32(obj + 0x68, 0xEBA2C);
    wr16(obj + 0x48, 0xCAA0);
    wr16(obj + 0x4A, 0xCF20);
    wr16(obj + 0x914, rd16(obj + 0x23C));
    wr16(obj + 0x1DC, 0);
    wr16(obj + 0x1DE, 0);
    TigerLeapCrouch(obj);
}

/* $03DB48. State $C, the flag 2, the boss counter up by $10, while +$17E runs, idling and
 * facing the player every 16 frames, then +$17E $C and, the counter at $1E0, the next
 * attack, the pounce within $A0 of the player, else the charge or the leap at random. */
void TigerIdle(uint16_t obj)
{
    wr16(TIGER_FLAG, 2);
    wr16(v_bossCounter, rd16(v_bossCounter) + 0x10);
    if ((int16_t)rd16(obj + 0x17E) < 0) {
        wr16(obj + 0x17E, 0xC);
        if ((int16_t)(rd16(v_bossCounter) - 0x1E0) >= 0) {
            wr16(v_bossCounter, 0x1E0);
            uint16_t dx, dy;
            uint32_t one;
            uint16_t dist = PlayerDistance(obj, &dx, &dy, &one);
            if ((int16_t)(dist - 0xA0) < 0) {
                TigerPounceStart(obj);
                return;
            }
            if (bit8(v_random, 0)) TigerChargeStart(obj);
            else TigerLeapStart(obj);
            return;
        }
    }
    TigerAnimateIdle(obj);
    if (!(rd16(v_gameFrames) & 0xF)) TigerFace(obj);
}

/* (loc_3DC24) The charge's script, then the parts placed. */
static void TigerAnimateCharge(uint16_t obj)
{
    TigerAnimate(0x03E42E, obj);
    TigerPlace(obj);
}

/* $03DBE6. State $10, the wind-up script, +$17E run out, the boss counter down by $A0, sound
 * $D0, both planes shaken by 4, bit 6 of +$261, the charge's speed $80000 toward the side
 * faced. */
void TigerChargeWind(uint16_t obj)
{
    if ((int16_t)rd16(obj + 0x17E) < 0) {
        wr16(v_bossCounter, rd16(v_bossCounter) - 0xA0);
        QueueSoundUnless2(0xD0);
        wr16(obj + 4, rd16(obj + 4) + 2);
        wr16(v_shakeLevelA, 4);
        wr16(v_shakeLevelB, 4);
        set8(obj + 0x261, 6);
        wr32(obj + 0x498, 0x80000);
        if (rd16(obj + 0x54)) wr32(obj + 0x498, (uint32_t)-(int32_t)rd32(obj + 0x498));
    }
    TigerAnimateCharge(obj);
}

/* $03DC32. State $12, the speed (+$498) toward 0 by $4000, the script to its end, then (the
 * boss counter still up) facing the player and the next attack, the pounce within $98, else
 * the leap or the charge at random. */
void TigerCharge(uint16_t obj)
{
    int32_t v = (int32_t)rd32(obj + 0x498);
    if (v) wr32(obj + 0x498, (uint32_t)(v < 0 ? v + 0x4000 : v - 0x4000));
    if ((int16_t)rd16(obj + 0x58) >= 0) {
        TigerAnimateCharge(obj);
        return;
    }
    if ((int16_t)rd16(v_bossCounter) < 0) {
        TigerIdleReset(obj);
        return;
    }
    wr32(obj + 0x498, 0);
    uint16_t dist = TigerFace(obj);
    uint16_t pick = rd16(v_random);
    if ((int16_t)(dist - 0x98) < 0) TigerPounceStart(obj);
    else if (!(pick & 2)) TigerLeapStart(obj);
    else TigerChargeStart(obj);
}

/* (loc_3DCBC) The swipe, state $28, +$17E 4 to $10 by 4 at random, bit 6 of +$261, the cursor
 * 4, facing the player. */
static void TigerSwipeStart(uint16_t obj)
{
    wr16(obj + 4, 0x28);
    wr16(obj + 0x17E, (uint16_t)((rd16(v_random) & 0xC) + 4));
    set8(obj + 0x261, 6);
    wr16(obj + 0x58, 4);
    wr16(obj + 0xC, 0xFFFF);
    TigerFace(obj);
    TigerSwipe(obj);
}

/* $03DCA8. State $E, the crouching script ($3E3F2) to its end, then the swipe. */
void TigerPounceWait(uint16_t obj)
{
    if ((int16_t)rd16(obj + 0x58) >= 0) {
        TigerAnimate(0x03E3F2, obj);
        TigerPlace(obj);
        return;
    }
    TigerSwipeStart(obj);
}

/* $03DCE6. State $28, the swipes' script ($3E3FC), at its third pose's start, the boss counter
 * down by $30, sound $D1 and the mapping by the frame. +$17E run out (the counter still up),
 * facing the player and the next, within $98 the leap or another swipe at random, else the
 * leap or the charge. */
void TigerSwipe(uint16_t obj)
{
    if ((int16_t)rd16(obj + 0x17E) < 0) {
        uint16_t dist = TigerFace(obj);
        if ((int16_t)rd16(v_bossCounter) < 0) {
            TigerIdleReset(obj);
            return;
        }
        uint16_t pick = rd16(v_random);
        if ((int16_t)(dist - 0x98) >= 0) {
            if (!(pick & 1)) TigerLeapStart(obj);
            else TigerChargeStart(obj);
            return;
        }
        if (!(pick & 3)) TigerLeapStart(obj);
        else TigerSwipeStart(obj);
        return;
    }
    TigerAnimate(0x03E3FC, obj);
    if (((rd16(obj + 0x58) - 4) & 0xC) == 8 && !rd16(obj + 0xC)) {
        wr16(v_bossCounter, rd16(v_bossCounter) - 0x30);
        QueueSoundUnless2(0xD1);
        TigerMapByFrame(obj);
    }
    TigerPlace(obj);
}

/* (loc_3DDB6) The leap's crouching script, then the parts placed. */
static void TigerAnimateLeap(uint16_t obj)
{
    TigerAnimate(0x03E444, obj);
    TigerPlace(obj);
}

/* $03DD8C. State $14, the crouch to +$17E -3, then the legs' slot the boss itself, up
 * $60000 (-$FFFA0000) at $20000 toward the side faced. */
void TigerLeapCrouch(uint16_t obj)
{
    if (rd16(obj + 0x17E) == 0xFFFD) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        wr16(obj + 0x4A, obj);
        wr32(obj + 0x1C, 0xFFFA0000);
        wr32(obj + 0x498, 0x20000);
        if (rd16(obj + 0x54)) wr32(obj + 0x498, (uint32_t)-(int32_t)rd32(obj + 0x498));
    }
    TigerAnimateLeap(obj);
}

/* (loc_3DDFA) The falling script, then the parts placed. */
static void TigerAnimateFall(uint16_t obj)
{
    TigerAnimate(0x03E456, obj);
    TigerPlace(obj);
}

/* $03DDC4. State $16, rising ($4000 a frame) to the top, then the mapping $EBA4A, bit 6 of
 * +$261, the script's start, the boss counter down by $E0, sound $D0. */
void TigerLeapUp(uint16_t obj)
{
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x4000);
    if ((int32_t)rd32(obj + 0x1C) < 0) {
        TigerAnimateLeap(obj);
        return;
    }
    wr32(obj + 0x68, 0xEBA4A);
    wr16(obj + 4, rd16(obj + 4) + 2);
    set8(obj + 0x261, 6);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(v_bossCounter, rd16(v_bossCounter) - 0xE0);
    QueueSoundUnless2(0xD0);
    TigerAnimateFall(obj);
}

/* (loc_3DE62) The landing script ($3E3E8), then the parts placed. */
static void TigerAnimateLanding(uint16_t obj)
{
    TigerAnimate(0x03E3E8, obj);
    TigerPlace(obj);
}

/* $03DE08. State $18, falling to the floor, then both planes shaken by 6, the camera dropped,
 * sound $A4, bit 6 of +$261 clear, the legs' slot $CF20, still. */
void TigerLeapFall(uint16_t obj)
{
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x4000);
    if ((int16_t)(rd16(obj + 0x914) - rd16(obj + 0x23C)) < 0) {
        TigerAnimateFall(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(v_shakeLevelA, 6);
    wr16(v_shakeLevelB, 6);
    wr32(CAM_BOUNCE_SPEED, 0xC000);
    wr16(CAM_BOUNCE, 0xFFFF);
    QueueSoundUnless2(0xA4);
    clr8(obj + 0x261, 6);
    wr16(obj + 0x914, rd16(obj + 0x23C));
    wr16(obj + 0x4A, 0xCF20);
    wr32(obj + 0x1C, 0);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    TigerAnimateLanding(obj);
}

/* $03DE70. State $1A, the speed toward 0 by $2000 while the landing script runs, at its end
 * (the boss counter still up) facing the player and the next, the charge past $A0, else the
 * pounce or the leap at random. */
void TigerLeapLand(uint16_t obj)
{
    if ((int16_t)rd16(obj + 0x58) < 0) {
        wr32(obj + 0x498, 0);
        uint16_t dist = TigerFace(obj);
        if ((int16_t)rd16(v_bossCounter) < 0) {
            TigerIdleReset(obj);
            return;
        }
        uint16_t pick = rd16(v_random);
        if ((int16_t)(dist - 0xA0) >= 0) TigerChargeStart(obj);
        else if (!(pick & 4)) TigerPounceStart(obj);
        else TigerLeapStart(obj);
        return;
    }
    int32_t v = (int32_t)rd32(obj + 0x498);
    if (v) v = v < 0 ? v + 0x2000 : v - 0x2000;
    wr32(obj + 0x498, (uint32_t)v);
    TigerAnimateLanding(obj);
}

/* (loc_3DEBA) The defeat, state $1C, the debris' sound in $30 frames, the mapping $EBA4A, the
 * script's start, the limbs' slots the boss itself, up $4C000 and $12000 to the right (facing
 * right) or, from map x $100 on, to the left, the flanks' sets 0, then this frame's flight. */
void TigerDefeatStart(uint16_t obj)
{
    wr16(obj + 4, 0x1C);
    wr16(DEBRIS_TIMER, 0x30);
    wr32(obj + 0x68, 0xEBA4A);
    wr16(obj + 0x58, 0);
    wr16(obj + 0xC, 0xFFFF);
    wr16(obj + 0x48, obj);
    wr16(obj + 0x4A, obj);
    wr32(obj + 0x1C, 0xFFFB4000);
    wr32(obj + 0x18, 0x12000);
    wr16(obj + 0x54, 0x100);
    if ((int16_t)(rd16(obj + 0xBC) - 0x100) >= 0) {
        wr32(obj + 0x18, (uint32_t)-(int32_t)rd32(obj + 0x18));
        wr16(obj + 0x54, 0);
    }
    TigerSides(obj);
    wr16(obj + 0x1DC, 0);
    wr16(obj + 0x1DE, 0);
    TigerDefeatFly(obj);
}

/* $03DF12. State $1C, the flash's line, up then down ($4000 a frame) to the floor, then +$11C
 * $C0, both planes shaken by 8, the camera dropped, still, the legs' slot $CF20, sound $A1.
 * The script $3E464, the parts placed, a puff. */
void TigerDefeatFly(uint16_t obj)
{
    FlashLine1();
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x4000);
    if ((int32_t)rd32(obj + 0x1C) >= 0 && (int16_t)(rd16(obj + 0x914) - rd16(obj + 0x23C)) >= 0) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        wr16(obj + 0x11C, 0xC0);
        wr16(v_shakeLevelA, 8);
        wr16(v_shakeLevelB, 8);
        wr32(CAM_BOUNCE_SPEED, 0xC000);
        wr16(CAM_BOUNCE, 0xFFFF);
        wr32(obj + 0x1C, 0);
        wr16(obj + 0x4A, 0xCF20);
        wr16(obj + 0x914, rd16(obj + 0x23C));
        QueueSoundUnless2(0xA1);
    }
    TigerAnimate(0x03E464, obj);
    TigerPlace(obj);
    TigerDefeatPuff(obj);
}

/* (loc_3DFBA) Both planes shaken by 2, the dying script ($3E46E), the parts placed, a puff. */
static void TigerAnimateDying(uint16_t obj)
{
    wr16(v_shakeLevelA, 2);
    wr16(v_shakeLevelB, 2);
    TigerAnimate(0x03E46E, obj);
    TigerPlace(obj);
    TigerDefeatPuff(obj);
}

/* $03DF7C. State $1E, the flash's line, +$11C frames (then +6 0, sound $14), the speed x
 * toward 0 by $1000, the dying script. */
void TigerDefeatShake(uint16_t obj)
{
    FlashLine1();
    wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
    if ((int16_t)rd16(obj + 0x11C) < 0) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        wr16(obj + 6, 0);
        QueueSoundUnless2(0x14);
    }
    int32_t v = (int32_t)rd32(obj + 0x18);
    if (v) wr32(obj + 0x18, (uint32_t)(v < 0 ? v + 0x1000 : v - 0x1000));
    TigerAnimateDying(obj);
}

/* $03DFD2. State $20, the flash's line, the tint up (+6) to $20 with the dying script, then
 * the boss hidden (+2 0), +$11C $20, +8 0, plane B's camera x -$150, every object but the
 * boss cleared. */
void TigerDefeatTint(uint16_t obj)
{
    FlashLine1();
    TigerTint(obj);
    wr16(obj + 6, rd16(obj + 6) + 1);
    if ((int16_t)(rd16(obj + 6) - 0x20) < 0) {
        TigerAnimateDying(obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 2, 0);
    wr16(obj + 0x11C, 0x20);
    wr16(obj + 8, 0);
    wr16(v_camBX, 0xFEB0);
    ClearObjectsBut(0x114, 0);
}

/* $03E014. State $22, the tint held +$11C frames, then Object150At's object, $20 lower. */
void TigerDefeatHold(uint16_t obj)
{
    wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
    if ((int16_t)rd16(obj + 0x11C) < 0) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        uint16_t slot = Object150At(obj);
        wr16(slot + 0x14, rd16(slot + 0x14) + 0x20);
    }
    TigerTint(obj);
}

/* $03E02E. State $24, the tint down by 2 to 0, then $80 frames. */
void TigerDefeatFade(uint16_t obj)
{
    wr16(obj + 6, rd16(obj + 6) - 2);
    if (!rd16(obj + 6)) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        wr16(obj + 0x11C, 0x80);
    }
    TigerTint(obj);
}

/* $03E042. State $26, after +$11C frames the boss is gone (bit 4 of the byte at +2). */
void TigerDefeatGone(uint16_t obj)
{
    wr16(obj + 0x11C, rd16(obj + 0x11C) - 1);
    if ((int16_t)rd16(obj + 0x11C) >= 0) return;
    set8(obj + 2, 4);
}
