/* Seven Force's second, third and fourth forms (bosses2_seven.c has the capsule and the first).
 * The second (type $430 at $C620, 21 parts) walks the floor that falls with the stage (type
 * $450 at $DB20), the camera scrolling left past the pickups and patterns of a list, the third
 * (type $434, 28 parts) flies in space with the player on it, both circling a target (type
 * $48C) and firing homing shots (type $490), the scroll lines bent each frame (never run in the
 * recorded play), the fourth (type $438, 30 parts) lands, flies, dives on the player, throws
 * its claws and fires ricochets (type $488). Alien Soldier's own code, ported instruction by
 * instruction. */
#include "game.h"

#define SINE 0x01B514u
#define CAPSULE 0xDC40u             /* type $428's slot, the forms start from its place */
#define FLOOR 0xDB20u               /* type $450's slot in form 2, type $48C's in form 3 */
#define FLOOR_X 0xDB30u
#define FLOOR_Y 0xDB34u
#define FLOOR_STANDING 0xDB76u      /* byte, the floor's +$56, 1 while it stands */
#define TRAIL 0x9800u               /* words, the angles' history (form 3), the spawn list's offset (form 2) */
#define TRAIL_ON 0x9804u            /* word, the spawn list runs */
#define TILES 0x9500u               /* 8 longs, form 3's scroll tiles */
#define ANIM 0x9400u                /* the parts' angles (a word and its step each) */
#define ANIM_HI 0x9410u             /* byte, the fifth's high byte */
#define SHOT_SLOT 0xD880u           /* form 3's shots, 4 slots */
#define GRAB_X 0xD110u              /* form 4's shots start from this part */
#define GRAB_Y 0xD114u
#define STAGE_END 0xA958u           /* byte, 1 ends the stage */
#define STAGE_FLAGS 0x8245u
#define PLAYER_STATE 0xA404u
#define PLAYER_X 0xA410u            /* the player object's x and y (16.16) */
#define PLAYER_Y 0xA414u
#define PLAYER_SIZE 0xA420u
#define HSCROLL 0xE602u             /* form 3's scroll lines, the planes' words by $20... */
#define VSCROLL 0xEC2Au             /* ...and the columns' */
#define FLASH_LIST 0x003E4Cu
#define FORM2_STATES 0x0569F0u      /* words from $56A06 */
#define FLOOR_STATES 0x057194u      /* words from $5719A */
#define FORM3_STATES 0x0574F8u      /* words from $5750E */
#define FORM4_STATES 0x057F1Eu      /* words from $57F36 */
#define SPAWN_LIST_END 0x0572B0u    /* the list form 2 runs after its own */
#define FORM3_SCRIPTS 0x05781Cu     /* 2 sets of 4 longs by the facing */
#define HOVER_SCRIPTS 0x05820Cu     /* 8 longs by the random number */
#define FIRE_SETS 0x0583D2u         /* 8 longs, a set of two longs and a word each */
#define SHOT_ATTRS 0x058BA2u        /* 4 words */

static uint16_t w(uint16_t obj, uint16_t off) { return rd16((uint16_t)(obj + off)); }
static void setw(uint16_t obj, uint16_t off, uint16_t v) { wr16((uint16_t)(obj + off), v); }
static void addw(uint16_t a, int16_t v) { wr16(a, (uint16_t)(rd16(a) + v)); }
static void addl(uint16_t a, uint32_t v) { wr32(a, rd32(a) + v); }
static void next_state(uint16_t obj) { addw((uint16_t)(obj + 4), 2); }
static int16_t sine(uint16_t at) { return (int16_t)rom16(SINE + at); }
static int16_t cosine(uint16_t at) { return (int16_t)rom16(SINE - 0x80 + at); }
static void d2_w(uint16_t v) { reg_d2 = (reg_d2 & 0xFFFF0000u) | v; }   /* move.w ...,d2 */
static uint32_t swap32(uint32_t v) { return (v >> 16) | (v << 16); }
static uint32_t asr7(uint32_t v) { return (uint32_t)((int32_t)v >> 7); }

/* bclr #n,$23E(a5), the script's flag, and whether it was set */
static int take_flag(uint16_t obj, int n)
{
    int was = bit8(O(obj, 0x23E), n);
    clr8(O(obj, 0x23E), n);
    return was;
}

/* the frames' start, the script from its start, no frames spent */
static void script_restart(uint16_t obj)
{
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
}

/* the parts' script (Force1Script's form), the flags cleared, while the frames +$C are spent,
 * the entries, $80 and a byte set the flags, -2 ends the script, -1 restarts it, else a word
 * (frames high, the tween's steps low) and the frame's offset from +$35C, tweened by `tween`;
 * then a frame spent and n+1 angles stepped */
static void run_script(uint32_t script, uint16_t n, void (*tween)(uint32_t, uint16_t, uint16_t), uint16_t obj)
{
    wr8(O(obj, 0x23E), 0);
    if ((int16_t)w(obj, 0xC) < 0) {
        for (;;) {
            int16_t d0 = (int16_t)w(obj, 0x58);
            if (d0 < 0) return;
            uint32_t at = script + (uint32_t)(int32_t)d0;
            if (rom8(at) == 0x80) {
                wr8(O(obj, 0x23E), rom8(at + 1));
                addw(O(obj, 0x58), 2);
                continue;
            }
            uint16_t d3 = rom16(at);
            if (d3 == 0xFFFE) {
                setw(obj, 0x58, d3);
                return;
            }
            if (d3 == 0xFFFF) {
                setw(obj, 0x58, 0);
                setw(obj, 0x29C, 0);
                continue;
            }
            wr16(v_scratch, d3);
            d3 &= 0xFF;
            uint32_t frame = rd32(O(obj, 0x35C)) + (uint32_t)(int32_t)(int16_t)rom16(at + 2);
            tween(frame, d3, obj);
            setw(obj, 0xC, rd8(v_scratch));
            addw(O(obj, 0x58), 4);
            addw(O(obj, 0x29C), 1);
            if ((int16_t)w(obj, 0xC) < 0) return;
            break;
        }
    }
    addw(O(obj, 0xC), -1);
    AnglesStep(ANIM, n);
}

/* ---- the second form ---- */

/* $05699C. Type $430, once started and set up, beaten means change 4, else the flash colours,
 * the eyes (set 6), the spawn list, then the state (the words at $569F0 from $56A06). */
void Force2(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 148 on entry, 92 on leaving) */
    uint32_t c = 12;
    if (!w(obj, 4)) c += 10;
    else if (c += 12 + 12, !w(obj, 8)) c += 10;
    else {
        c += 8 + 16;
        if (bit8(v_flashFlags, 2)) c += 10;
        else if (c += 8 + 16, bit8(v_flashFlags, 1)) c += 10;
        else if (c += 8 + 12, rd16(v_bossHealth)) c += 10;
        else {
            cpu_charge_insn(c + 8 + 4 + 12);
            SevenForceChange(4);
            return;
        }
        cpu_charge_insn(c + 12 + 20);
        FlashColours(FLASH_LIST);
        cpu_charge_insn(4 + 20);
        SevenForceEyes(6);
        cpu_charge_insn(18);
        Force2Spawner(obj);
        c = 0;
    }
    cpu_charge_insn(c + 12 + 14 + 16 + 8);   /* move.w, movea.w (d8,pc,Xn), adda.l, jmp (a0) */
    BossState(obj, FORM2_STATES, 0x056A06);
}

/* (loc_56AE4) Ready, state 4, bits 2 and 3 of +2 off, the script from its start, the mirror
 * and its base $100, the angles from the table at $57172, state 4 at once. */
static void ready2(uint16_t obj)
{
    setw(obj, 4, 4);
    clr8(O(obj, 2), 3);
    clr8(O(obj, 2), 2);
    script_restart(obj);
    setw(obj, 0x50, 0x100);
    setw(obj, 0x47C, 0x100);
    Force2AnglesSet(0x057172);
    Force2State04(obj);
}

/* $056A06. State 0, set up (health $7000, the metasprite from the tables at $59F88, $59FDC,
 * $59FF2, 21 parts, the offsets at $5A01C, the frames at $57132), type $430, no spawn list,
 * the floor (type $450 at $DB20), the place and speeds from the capsule, then ready (the code
 * before loc_56AE4 is skipped). */
void Force2Init(uint16_t obj)
{
    setw(obj, 8, 1);
    wr16(v_bossHealth, 0x7000);
    wr16(v_bossHealthMax, 0x7000);
    wr16(v_scratch, 0x300);
    MetaBuildRoot(obj, 20, 0x059F88, 0x059FDC, 0x059FF2, obj);   /* (a4, the object itself) */
    wr32(O(obj, 0x2FC), 0x5A01C);
    wr32(O(obj, 0x35C), 0x57132);
    wr16(obj, 0x430);
    setw(obj, 2, 0xCC00);
    wr16(TRAIL_ON, 0);
    wr16(FLOOR, 0x450);
    wr16(FLOOR + 4, 0);
    setw(obj, 0x10, rd16(CAPSULE + 0x10));
    setw(obj, 0x14, rd16(CAPSULE + 0x14));
    wr32(O(obj, 0x18), rd32(CAPSULE + 0x18));
    wr32(O(obj, 0x1C), rd32(CAPSULE + 0x1C));
    setw(obj, 0x1DE, 2);
    ready2(obj);
}

/* $056ABA. State 2 (never run), on the floor, moved by the pad, the script at $570F8. */
void Force2State02(uint16_t obj)
{
    setw(obj, 0x14, rd16(FLOOR_Y));
    if (bit8(v_padHeld, 2)) addw(O(obj, 0x10), -4);
    if (bit8(v_padHeld, 3)) addw(O(obj, 0x10), 4);
    Force2Draw(0x0570F8, obj);
}

/* $056B16. State 4, the script at $570FE, the mirror from the fifth angle's high byte, the
 * script over means the leap, bits 0, 2 and 3 of +2, a sound, the boxes (the list at $1BF1A),
 * state 6 at once. */
void Force2State04(uint16_t obj)
{
    if ((int16_t)w(obj, 0x58) >= 0) {
        Force2Draw(0x0570FE, obj);
        setw(obj, 0x50, (uint16_t)(int16_t)(int8_t)rd8(ANIM_HI));
        return;
    }
    next_state(obj);
    setw(obj, 0x50, 0);
    set8(O(obj, 2), 3);
    set8(O(obj, 2), 2);
    set8(O(obj, 2), 0);
    script_restart(obj);
    QueueSoundUnless2(0xF0);
    ObjectsBoxes(0x01BF1A);
    Force2State06(obj);
}

/* $056B6C. State 6, the fall gains $2000, falling onto the floor, the x speed an eighth, a
 * bounce at -2 (+$4DC), the script from its start, state 8 at once. Else the script at
 * $57114. */
void Force2State06(uint16_t obj)
{
    addl(O(obj, 0x1C), 0x2000);
    if ((int32_t)rd32(O(obj, 0x1C)) >= 0 && (int16_t)(rd16(FLOOR_Y) - w(obj, 0x14)) < 0) {
        next_state(obj);
        wr32(O(obj, 0x18), (uint32_t)((int32_t)rd32(O(obj, 0x18)) >> 3));
        wr32(O(obj, 0x1C), 0xFFFE0000u);
        setw(obj, 0x4DC, 1);
        script_restart(obj);
        Force2State08(obj);
        return;
    }
    Force2Draw(0x057114, obj);
}

/* $056BB0. State 8, the bounce falls to the floor and stops, on the floor, at x $1C0 state $A
 * with $40 frames, else the script at $57120. */
void Force2State08(uint16_t obj)
{
    if (w(obj, 0x4DC)) {
        addl(O(obj, 0x1C), 0x2000);
        if ((int32_t)rd32(O(obj, 0x1C)) < 0 || (int16_t)(rd16(FLOOR_Y) - w(obj, 0x14)) >= 0) {
            Force2Draw(0x057120, obj);
            return;
        }
        wr32(O(obj, 0x18), 0);
        wr32(O(obj, 0x1C), 0);
        setw(obj, 0x4DC, 0);
    }
    setw(obj, 0x14, rd16(FLOOR_Y));
    if ((int16_t)(w(obj, 0x10) - 0x1C0) < 0) {
        Force2Draw(0x057120, obj);
        return;
    }
    next_state(obj);
    script_restart(obj);
    setw(obj, 0x11C, 0x40);
    Force2State0A(obj);
}

/* (loc_56C48) The script from its start with no order. */
static void script_reset(uint16_t obj)
{
    setw(obj, 0x47E, 0);
    script_restart(obj);
}

/* (loc_56C56) The patrol, state $C, state $C at once. */
static void patrol_start(uint16_t obj)
{
    setw(obj, 4, 0xC);
    Force2State0C(obj);
}

/* (loc_56EAC) On the floor, then the frame. */
static void draw_on_floor(uint32_t script, uint16_t obj)
{
    setw(obj, 0x14, rd16(FLOOR_Y));
    Force2Draw(script, obj);
}

/* $056C04. State $A, the frames down, walking toward x $180 (the script at $57108), then the
 * flash flags cleared, the timer on, the spawn list (from $573E6, its offset $10), the target
 * x $18C, the patrol. */
void Force2State0A(uint16_t obj)
{
    addw(O(obj, 0x11C), -1);
    if ((int16_t)w(obj, 0x11C) >= 0) {
        Force2ApproachX(0x180, obj);
        draw_on_floor(0x057108, obj);
        return;
    }
    wr8(v_flashFlags, 0);
    clr8(v_timerStop, 0);
    wr16(TRAIL_ON, 1);
    wr32(O(obj, 0x59C), 0x573E6);
    wr16(TRAIL, 0x10);
    setw(obj, 0x11E, 0x18C);
    setw(obj, 0x4DC, 0);
    patrol_start(obj);
}

/* $056C5C. State $C, the patrol, the script $57108, the floor fallen means the leap (state
 * $E). A bounce falls to the floor (plane A shaken). On the floor, the list's order, 4 a
 * target x from +$5E, 2 state $10, 6 state $12, 8 state $14, else toward the target with a
 * sound every eighth frame. */
void Force2State0C(uint16_t obj)
{
    wr32(O(obj, 0x53C), 0x057108);
    if (!rd8(FLOOR_STANDING)) {
        setw(obj, 4, 0xE);
        script_restart(obj);
        Force2State0E(obj);
        return;
    }
    int landed = 1;
    if (w(obj, 0x4DC)) {
        addl(O(obj, 0x1C), 0x2000);
        if ((int32_t)rd32(O(obj, 0x1C)) < 0 || (int16_t)(rd16(FLOOR_Y) - w(obj, 0x14)) >= 0) {
            landed = 0;
        } else {
            wr16(v_shakeLevelA, 1);
            setw(obj, 0x4DC, 0);
            wr32(O(obj, 0x1C), 0);
        }
    }
    if (landed) setw(obj, 0x14, rd16(FLOOR_Y));
    if (w(obj, 0x47E) == 4) {
        setw(obj, 0x47E, 0);
        setw(obj, 0x11E, w(obj, 0x5E));
    } else if (w(obj, 0x47E) == 2) {
        setw(obj, 4, 0x10);
        script_restart(obj);
        Force2State10(obj);
        return;
    } else if (w(obj, 0x47E) == 6) {
        setw(obj, 4, 0x12);
        script_restart(obj);
        Force2State12(obj);
        return;
    } else if (w(obj, 0x47E) == 8) {
        setw(obj, 4, 0x14);
        script_restart(obj);
        Force2State14(obj);
        return;
    }
    Force2Approach(obj);
    Force2Sound8(0xD8);
    Force2Draw(0x057108, obj);
}

/* $056CF4. State $E, the leap, the fall gains $2000 up to 6.5, landing on a standing floor, a
 * bounce at -1.5 with a sound and plane A shaken, the patrol. Else the script at +$53C. */
void Force2State0E(uint16_t obj)
{
    int rising = 0;
    if ((int32_t)rd32(O(obj, 0x1C)) < 0x68000) {
        addl(O(obj, 0x1C), 0x2000);
        rising = (int32_t)rd32(O(obj, 0x1C)) < 0;
    }
    if (!rising && rd8(FLOOR_STANDING) && (int16_t)(rd16(FLOOR_Y) - w(obj, 0x14)) < 0) {
        next_state(obj);
        wr32(O(obj, 0x1C), 0xFFFE8000u);
        setw(obj, 0x4DC, 1);
        script_restart(obj);
        QueueSoundUnless2(0x48);
        wr16(v_shakeLevelA, 2);
        patrol_start(obj);
        return;
    }
    Force2Draw(rd32(O(obj, 0x53C)), obj);
}

/* $056D60. State $12, the list's orders as the patrol's (4 never ran), the x speed decays by
 * $2000 to 0 (the script at $57114, or at $57120 when still). */
void Force2State12(uint16_t obj)
{
    if (w(obj, 0x47E) == 4) {    /* never ran */
        setw(obj, 0x47E, 0);
        setw(obj, 0x11E, w(obj, 0x5E));
        script_reset(obj);
        patrol_start(obj);
        return;
    }
    if (w(obj, 0x47E) == 2) {
        setw(obj, 4, 0x10);
        script_restart(obj);
        Force2State10(obj);
        return;
    }
    if (w(obj, 0x47E) == 8) {
        setw(obj, 4, 0x14);
        script_restart(obj);
        Force2State14(obj);
        return;
    }
    int32_t v = (int32_t)rd32(O(obj, 0x18));
    if (!v) {
        draw_on_floor(0x057120, obj);
        return;
    }
    if (v >= 0) {    /* never ran */
        addl(O(obj, 0x18), (uint32_t)-0x2000);
        if ((int32_t)rd32(O(obj, 0x18)) < 0) wr32(O(obj, 0x18), 0);
    } else {
        addl(O(obj, 0x18), 0x2000);
        if ((int32_t)rd32(O(obj, 0x18)) >= 0) wr32(O(obj, 0x18), 0);
    }
    draw_on_floor(0x057114, obj);
}

/* $056DD0. State $10, the retreat, the script $5711A, the floor fallen means the leap, plane A
 * shaken, under x $D0 the target $B0 and the patrol, else leftward faster to 5 with a sound
 * every fourth frame. */
void Force2State10(uint16_t obj)
{
    wr32(O(obj, 0x53C), 0x05711A);
    if (!rd8(FLOOR_STANDING)) {
        setw(obj, 4, 0xE);
        script_restart(obj);
        Force2State0E(obj);
        return;
    }
    wr16(v_shakeLevelA, 1);
    if ((int16_t)(w(obj, 0x10) - 0xD0) < 0) {
        setw(obj, 0x11E, 0xB0);
        script_reset(obj);
        patrol_start(obj);
        return;
    }
    if ((int32_t)rd32(O(obj, 0x18)) >= 0 || (int32_t)rd32(O(obj, 0x18)) >= (int32_t)0xFFFB0000)
        addl(O(obj, 0x18), (uint32_t)-0x800);
    Force2Sound4(0xF2);
    draw_on_floor(0x05711A, obj);
}

/* $056E32. State $14, the charge, at x $180 the target $18C and the patrol, else rightward
 * faster to 2.25 with a sound every fourth frame, the script at $5710E. */
void Force2State14(uint16_t obj)
{
    if ((int16_t)(w(obj, 0x10) - 0x180) >= 0) {
        setw(obj, 0x11E, 0x18C);
        script_reset(obj);
        patrol_start(obj);
        return;
    }
    int32_t v = (int32_t)rd32(O(obj, 0x18));
    if (v >= 0 || (int32_t)((uint32_t)v - 0x24000u) < 0) addl(O(obj, 0x18), 0x800);
    Force2Sound4(0xF3);
    draw_on_floor(0x05710E, obj);
}

/* $056E6E. The x speed toward the target +$11E. */
void Force2Approach(uint16_t obj)
{
    Force2ApproachX(w(obj, 0x11E), obj);
}

/* $056E72. The x speed toward `x`, by $2000 a frame, leftward to -2.25, rightward to 1.125. */
void Force2ApproachX(uint16_t x, uint16_t obj)
{
    int32_t v = (int32_t)rd32(O(obj, 0x18));
    if ((int16_t)(x - w(obj, 0x10)) < 0) {
        if (v >= 0 || v >= (int32_t)0xFFFDC000) addl(O(obj, 0x18), (uint32_t)-0x2000);
        return;
    }
    if (v < 0 || v < 0x12000) addl(O(obj, 0x18), 0x2000);
}

/* $056EB4. The frame, the script, the angles, the metasprite on screen. */
void Force2Draw(uint32_t script, uint16_t obj)
{
    Force2Script(script, obj);
    Force2Angles(ANIM, 0x1FE, obj);
    MetaUpdate(obj, 19);
}

/* $056EC4. The legs' angles from the values at a0, each leg's four joints a quarter turn
 * apart from the body's first four parts, the fifth byte lifts the legs' parts (half for the
 * body's), the sixth turns the body's mirror base +$3BC, the seventh the mirror +$54 from its
 * base +$47C. */
void Force2Angles(uint16_t values, uint16_t mask, uint16_t obj)
{
    uint16_t d6 = 0x80, d0, d2;
    setw(obj, 0xB6, 0);
    setw(obj, 0x296, 0x80);
    setw(obj, 0x476, 0x100);
    setw(obj, 0x656, 0x180);
    d0 = (uint16_t)(rd8(values) << 1);
    d2 = d0;
    d0 &= mask;
    setw(obj, 0x116, d0);
    d0 = (uint16_t)((d0 + d6) & mask);
    setw(obj, 0x2F6, d0);
    d0 = (uint16_t)((d0 + d6) & mask);
    setw(obj, 0x4D6, d0);
    d0 = (uint16_t)((d0 + d6) & mask);
    setw(obj, 0x6B6, d0);
    d0 = (uint16_t)((rd8(O(values, 4)) << 1) + d2);
    d2 = d0;
    d0 &= mask;
    setw(obj, 0x176, d0);
    d0 = (uint16_t)((d0 + d6) & mask);
    setw(obj, 0x356, d0);
    d0 = (uint16_t)((d0 + d6) & mask);
    setw(obj, 0x536, d0);
    d0 = (uint16_t)((d0 + d6) & mask);
    setw(obj, 0x716, d0);
    d0 = (uint16_t)((rd8(O(values, 8)) << 1) + d2);
    d2 = d0;
    d0 &= mask;
    setw(obj, 0x1D6, d0);
    d0 = (uint16_t)((d0 + d6) & mask);
    setw(obj, 0x3B6, d0);
    d0 = (uint16_t)((d0 + d6) & mask);
    setw(obj, 0x596, d0);
    d0 = (uint16_t)((d0 + d6) & mask);
    setw(obj, 0x776, d0);
    d0 = (uint16_t)((rd8(O(values, 0xC)) << 1) + d2);
    d2 = d0;
    d0 &= mask;
    setw(obj, 0x236, d0);
    d0 = (uint16_t)((d0 + d6) & mask);
    setw(obj, 0x416, d0);
    d0 = (uint16_t)((d0 + d6) & mask);
    setw(obj, 0x5F6, d0);
    d0 = (uint16_t)((d0 + d6) & mask);
    setw(obj, 0x7D6, d0);
    int16_t d1 = (int8_t)rd8(O(values, 0x10));
    int16_t half = (int16_t)(d1 >> 1);
    d2_w((uint16_t)half);
    setw(obj, 0xB4, (uint16_t)(w(obj, 0xB2) + half));
    setw(obj, 0x294, (uint16_t)(w(obj, 0x292) + half));
    setw(obj, 0x474, (uint16_t)(w(obj, 0x472) + half));
    setw(obj, 0x654, (uint16_t)(w(obj, 0x652) + half));
    Force2LegLift(0xC680, (uint16_t)d1);
    Force2LegLift(0xC860, (uint16_t)d1);
    Force2LegLift(0xCA40, (uint16_t)d1);
    Force2LegLift(0xCC20, (uint16_t)d1);
    int32_t t = (int8_t)rd8(O(values, 0x14));   /* ext.w, ext.l, swap, asr.l #2 */
    uint32_t turn = ((uint32_t)(uint16_t)t << 16) | (t < 0 ? 0xFFFFu : 0u);
    addl(O(obj, 0x3BC), (uint32_t)((int32_t)turn >> 2));
    setw(obj, 0x56, w(obj, 0x3BC));
    uint16_t m = (uint16_t)(((rd8(O(values, 0x18)) << 1) + w(obj, 0x47C)) & mask);
    setw(obj, 0x54, m);
}

/* $056FF6. A leg's four parts' radii, their bases plus `lift`. */
void Force2LegLift(uint16_t leg, uint16_t lift)
{
    wr16(O(leg, 0xB4), (uint16_t)(rd16(O(leg, 0xB2)) + lift));
    wr16(O(leg, 0x114), (uint16_t)(rd16(O(leg, 0x112)) + lift));
    wr16(O(leg, 0x174), (uint16_t)(rd16(O(leg, 0x172)) + lift));
    wr16(O(leg, 0x1D4), (uint16_t)(rd16(O(leg, 0x1D2)) + lift));
}

/* $057020. The sound every fourth frame. */
void Force2Sound4(uint8_t sound)
{
    if (rd16(v_gameFrames) & 3) return;
    QueueSoundUnless2(sound);
}

/* $057032. The sound every eighth frame. */
void Force2Sound8(uint8_t sound)
{
    if (rd16(v_gameFrames) & 7) return;
    QueueSoundUnless2(sound);
}

/* $057044. The script (8 angles). */
void Force2Script(uint32_t script, uint16_t obj)
{
    run_script(script, 7, Force2Tween, obj);
}

/* $0570D8. The tween of the 8 values to the frame at a0 in `steps` frames. */
void Force2Tween(uint32_t frame, uint16_t steps, uint16_t obj)
{
    /* by instruction, movea.l, moveq, movea.w, move.w, jmp and AnglesTween */
    cpu_charge_insn(52 + AnglesTweenTime(frame, rd32(O(obj, 0x2FC)), ANIM, steps, 7));
    setw(obj, 0xC, steps);
    AnglesTween(frame, rd32(O(obj, 0x2FC)), ANIM, steps, 7);
}

/* $0570EC. The 8 values set from a0. */
void Force2AnglesSet(uint32_t values)
{
    AnglesSet(values, ANIM, 7);
}

/* ---- the floor ---- */

/* $05717A. Type $450, at the form's x, its terrain bits cleared, the state (the words at
 * $57194 from $5719A). */
void Force2Floor(uint16_t obj)
{
    setw(obj, 0x10, rd16(0xC630));
    setw(obj, 6, 0);
    BossState(obj, FLOOR_STATES, 0x05719A);
}

/* (loc_571BC) Standing, state 2, no fall, +$56 1. */
static void floor_rest(uint16_t obj)
{
    setw(obj, 4, 2);
    wr32(O(obj, 0x1C), 0);
    wr8(O(obj, 0x56), 1);
}

/* $05719A. State 0, a terrain probe's object at y $128, standing. */
void Force2FloorInit(uint16_t obj)
{
    next_state(obj);
    setw(obj, 2, 0x400);
    setw(obj, 0xE, 0xC480);
    setw(obj, 8, 0x500);
    setw(obj, 0xA, 0xF8F8);
    setw(obj, 0x14, 0x128);
    floor_rest(obj);
}

/* $0571CE. State 2, on the terrain below, none under it means the fall (state 4, +$56 0). */
void Force2FloorStand(uint16_t obj)
{
    TerrainDown(obj);
    if (bit8(O(obj, 6), 0)) return;
    setw(obj, 4, 4);
    wr8(O(obj, 0x56), 0);
}

/* $0571EA. State 4, the fall gains $4000 a frame to 7, on terrain again, standing. */
void Force2FloorFall(uint16_t obj)
{
    if ((int16_t)(w(obj, 0x1C) - 7) < 0) addl(O(obj, 0x1C), 0x4000);
    TerrainDownFalling(obj);
    if (bit8(O(obj, 6), 0)) floor_rest(obj);
}

/* $05720C. The spawn list at +$59C by the offset TRAIL while TRAIL_ON, an entry is a camera x,
 * a y (bit 15, only above the easiest setting), a word for +$5E and a type, a negative x ends
 * the list (TRAIL_ON off, -2 means the list at $572B0 next, else the entries after it). When
 * the camera is past the x, a zero y gives the form the order (+$47E) and +$5E, else the
 * object in a free slot, $80 right of the x on screen, a health pickup when the type is
 * negative ($8000 small, else big). */
void Force2Spawner(uint16_t obj)
{
    if (!rd16(TRAIL_ON)) return;
    uint32_t a4 = rd32(O(obj, 0x59C));
    uint16_t d1 = rd16(TRAIL);
    uint16_t d2 = rom16(a4 + d1);
    if ((int16_t)d2 < 0) {
        wr16(TRAIL, 0);
        wr16(TRAIL_ON, 0);
        if (d2 == 0xFFFE) {
            wr32(O(obj, 0x59C), SPAWN_LIST_END);
            d2_w(d2);
            return;
        }
        d1 = (uint16_t)(d1 + 2);
        a4 += d1;
        wr32(O(obj, 0x59C), a4);
    }
    uint16_t d4 = rd16(v_camX);
    if (d4 != d2 && (int16_t)(d4 - d2) >= 0) {
        d2_w(d2);
        return;
    }
    addw(TRAIL, 8);
    uint16_t d5 = rom16(a4 + d1 + 2);
    if (!d5) {
        setw(obj, 0x47E, rom16(a4 + d1 + 6));
        setw(obj, 0x5E, rom16(a4 + d1 + 4));
        d2_w(d2);
        return;
    }
    if (!rd16(v_difficulty) && (int16_t)d5 < 0) {    /* never ran */
        d2_w(d2);
        return;
    }
    uint16_t a0, type;
    if (!FreeSlot28Down(&a0, &type)) {
        d2_w(d2);
        return;
    }
    d2 = (uint16_t)(rom16(a4 + d1) - d4 + 0x80);
    d2_w(d2);
    wr16(O(a0, 0x10), d2);
    d5 &= 0x7FFF;
    wr16(O(a0, 0x14), d5);
    wr16(O(a0, 0x5E), rom16(a4 + d1 + 4));
    wr16(a0, rom16(a4 + d1 + 6));
    if ((int16_t)rd16(a0) >= 0) return;
    if (rd16(a0) == 0x8000) {
        DropHealthSmall(a0);
        return;
    }
    DropHealthBig(a0);
}

/* ---- the third form (never run) ---- */

/* $057498. Type $434, once started and set up, beaten means a sound, the stage's bit 7 off
 * and change $E, else the flash colours and the eyes (set 12), then the state (the words at
 * $574F8 from $5750E). */
void Force3(uint16_t obj)
{
    if (w(obj, 4) && w(obj, 8)) {
        if (!bit8(v_flashFlags, 2) && !bit8(v_flashFlags, 1) && !rd16(v_bossHealth)) {
            QueueSoundUnless2(0xC1);
            clr8(STAGE_FLAGS, 7);
            SevenForceChange(14);
            return;
        }
        FlashColours(FLASH_LIST);
        SevenForceEyes(12);
    }
    BossState(obj, FORM3_STATES, 0x05750E);
}

/* (loc_575DE) Ready, the stage's bit 7, the shots' priority, state 4 from the script's start,
 * the mirror base -$10, the hit parts part 1, $80 frames, the angles from the frames' base,
 * state 4 at once. */
static void ready3(uint16_t obj)
{
    set8(STAGE_FLAGS, 7);
    wr16(v_shotPriority, 0x8000);
    setw(obj, 4, 4);
    script_restart(obj);
    setw(obj, 0x3BC, 0xFFF0);
    setw(obj, 0x48, 0xC680);
    setw(obj, 0x4A, 0xC680);
    setw(obj, 0x11C, 0x80);
    Force3AnglesSet(0x057D18);
    Force3State04(obj);
}

/* $05750E. State 0 (and the rebuild in state $A), set up, +$1DE 2, the shots' priority,
 * ready. */
void Force3Init(uint16_t obj)
{
    Force3Build(obj);
    setw(obj, 0x1DE, 2);
    wr16(v_shotPriority, 0x8000);
    ready3(obj);
}

/* $057520. The metasprite from the tables at $5A1D4, $5A244, $5A260 (28 parts), the offsets at
 * $5A298, the frames at $57D18, type $434. */
void Force3Build(uint16_t obj)
{
    setw(obj, 8, 1);
    wr16(v_scratch, 0x300);
    MetaBuildRoot(obj, 27, 0x05A1D4, 0x05A244, 0x05A260, obj);   /* (a4, the object itself) */
    wr32(O(obj, 0x2FC), 0x5A298);
    wr32(O(obj, 0x35C), 0x57D18);
    wr16(obj, 0x434);
    setw(obj, 2, 0xCC00);
    setw(obj, 6, 0);
}

/* (loc_57A72) The frame, the script, the angles, the metasprite on screen. */
static void draw3(uint32_t script, uint16_t obj)
{
    Force3Script(script, obj);
    Force3Angles(ANIM, 0x1FE, obj);
    MetaUpdate(obj, 26);
}

/* $0575B6. State 2, the angle turned by the pad, the script at $57C9A. */
void Force3State02(uint16_t obj)
{
    if (bit8(v_padHeld, 2)) addw(O(obj, 0x56), 2);
    if (bit8(v_padHeld, 3)) addw(O(obj, 0x56), -2);
    setw(obj, 0x56, (uint16_t)(w(obj, 0x56) & 0x1FE));
    draw3(0x057C9A, obj);
}

/* $05761C. State 4, +$70 the player's x, +$74 $1A0 under the camera's top, the frames down
 * (the script at $57CBE), then the stage's bit 0, the player's state $58. */
void Force3State04(uint16_t obj)
{
    setw(obj, 0x70, rd16(PLAYER_X));
    setw(obj, 0x74, (uint16_t)(rd16(v_camY) - 0xE200 + 0x1A0));
    addw(O(obj, 0x11C), -1);
    if ((int16_t)w(obj, 0x11C) >= 0) {
        draw3(0x057CBE, obj);
        return;
    }
    next_state(obj);
    set8(STAGE_FLAGS, 0);
    wr16(PLAYER_STATE, 0x58);
    Force3State06(obj);
}

/* $057652. State 6, the player at (+$70, part 18's y), the script at $57CBE over, health
 * $7000, the stage's end flag, the parts' slots cleared, hidden and not set up, the player
 * scripted and drawn, its state 0, its y $200. */
void Force3State06(uint16_t obj)
{
    wr16(PLAYER_Y, w(obj, 0x6D4));
    wr16(PLAYER_X, w(obj, 0x70));
    if ((int16_t)w(obj, 0x58) >= 0) {
        draw3(0x057CBE, obj);
        return;
    }
    next_state(obj);
    wr16(v_bossHealth, 0x7000);
    wr16(v_bossHealthMax, 0x7000);
    wr8(STAGE_END, 1);
    ClearSlotsBut(0xC680, 0, 0, 0, 26);
    setw(obj, 2, 0);
    setw(obj, 8, 0);
    set8(v_playerMode, 2);
    wr16(PLAYER_STATE, 0);
    wr16(PLAYER_Y, 0x200);
}

/* $0576AE. State 8, nothing. */
void Force3State08(uint16_t obj)
{
    (void)obj;
}

/* $0576B0. State $A, set up again (state 4 runs once), then state $C at ($180, $188), the
 * mirror base -$10, the hit parts itself, bit 0 of +2, the script from its start, state $C at
 * once. */
void Force3State0A(uint16_t obj)
{
    Force3Init(obj);
    setw(obj, 4, 0xC);
    setw(obj, 0x3BC, 0xFFF0);
    setw(obj, 0x48, obj);
    setw(obj, 0x4A, obj);
    setw(obj, 0x10, 0x180);
    setw(obj, 0x14, 0x188);
    set8(O(obj, 2), 0);
    script_restart(obj);
    Force3State0C(obj);
}

/* $0576E4. State $C, the script at $57CAC until the stage's end flag, then a screen filled a
 * row a frame (plane $6000, $20 rows, the tile $A2FF). */
void Force3State0C(uint16_t obj)
{
    if (!rd8(STAGE_END)) {
        draw3(0x057CAC, obj);
        return;
    }
    next_state(obj);
    wr16(v_rowPlane, 0x6000);
    wr16(v_rowCount, 0x1F);
    wr16(v_rowX, 0xA2FF);
    Force3State0E(obj);
}

/* $05770A. State $E, a row a frame, done, $40 frames. */
void Force3State0E(uint16_t obj)
{
    FillNextRow();
    if ((int16_t)rd16(v_rowCount) >= 0) {
        draw3(0x057CAC, obj);
        return;
    }
    next_state(obj);
    setw(obj, 0x11C, 0x40);
    Force3State10(obj);
}

/* (loc_5778A) The chase anew, the script from its start, state $12 with the hit parts part 1,
 * state $12 at once. */
static void chase_reset(uint16_t obj)
{
    script_restart(obj);
    setw(obj, 4, 0x12);
    setw(obj, 0x48, 0xC680);
    setw(obj, 0x4A, 0xC680);
    Force3State12(obj);
}

/* $05772A. State $10, the frames down (the script at $57CAC), then the target, the colours at
 * $C05C, a sound, the input script 0, the camera's range $20 wider, the flash flags cleared,
 * the timer on, the boxes (the list at $1BF2A), bit 0 of +2 off and of +$62 on, the chase. */
void Force3State10(uint16_t obj)
{
    addw(O(obj, 0x11C), -1);
    if ((int16_t)w(obj, 0x11C) >= 0) {
        draw3(0x057CAC, obj);
        return;
    }
    uint32_t copy;
    Force3Target();
    LoadColours(0x00C05C, &copy);
    QueueSoundUnless2(0xF9);
    wr16(v_inputScript, 0);
    addw(v_camMinX, -0x20);
    addw(v_camMaxX, 0x20);
    wr8(v_flashFlags, 0);
    clr8(v_timerStop, 0);
    ObjectsBoxes(0x01BF2A);
    clr8(O(obj, 2), 0);
    set8(O(obj, 0x62), 0);
    setw(obj, 4, 0x12);
    setw(obj, 0x48, 0xC680);
    setw(obj, 0x4A, 0xC680);
    Force3State12(obj);
}

/* $0577A6. State $12, the chase, the facing from +$70 against the target, unchanged, a shot,
 * the orbit and the script at $57CAC, changed, state $14 from the script's start with one of
 * the four scripts of its side (the tables at $5781C, $5782C) by the random number. */
void Force3State12(uint16_t obj)
{
    uint16_t d1 = w(obj, 0x54);
    setw(obj, 0x54, 0);
    if ((int16_t)(w(obj, 0x70) - rd16(FLOOR_X)) < 0) setw(obj, 0x54, 0x100);
    if (d1 == w(obj, 0x54)) {
        Force3Fire(obj);
        Force3Orbit(obj);
        draw3(0x057CAC, obj);
        return;
    }
    setw(obj, 4, 0x14);
    script_restart(obj);
    uint32_t table = FORM3_SCRIPTS;
    if (!w(obj, 0x54)) table = FORM3_SCRIPTS + 0x10;
    wr32(O(obj, 0x71C), rom32(table + (rd16(v_random) & 0xC)));
    Force3State14(obj);
}

/* $057806. State $14, the turn, the script over means the chase anew, else the orbit and the
 * script at +$71C. */
void Force3State14(uint16_t obj)
{
    if ((int16_t)w(obj, 0x58) < 0) {
        chase_reset(obj);
        return;
    }
    Force3Orbit(obj);
    draw3(rd32(O(obj, 0x71C)), obj);
}

/* the sine index a quarter turn on from the direction (dx, dy), Atan2's angle over 128, plus
 * $80, even */
static uint16_t quarter_on(uint16_t dx, uint16_t dy)
{
    uint32_t d1 = dy, a0;
    uint16_t d2 = Atan2(dx, &d1, &a0);
    d2 = (uint16_t)(((int16_t)d2 >> 7) + 0x80) & 0x1FE;
    d2_w(d2);
    return d2;
}

/* $05783C. The orbit, the tiles, the player round the target at 5 and $C (its y at most $158),
 * +$70 and +$74 round it at 4 and $D (within $60-$1E0 and $80-$158), the four parts' turning
 * speeds added (+$4DC, +$65C, +$53C, +$6BC), the scroll lines, 12 pairs of plane words from
 * $E602 outward by $20 with $60 less the camera's x plus and minus a growing offset (by
 * +$4DC, or +$65C on odd frames), 10 pairs of column words from $EC2A by 4 with an offset
 * growing by +$53C (or +$6BC). */
void Force3Orbit(uint16_t obj)
{
    Force3ScrollTiles();
    uint16_t d2 = quarter_on((uint16_t)(rd16(PLAYER_X) - rd16(FLOOR_X)), (uint16_t)(rd16(PLAYER_Y) - rd16(FLOOR_Y)));
    int32_t d0 = (int32_t)cosine(d2) * 5, d1 = (int32_t)sine(d2) * 0xC;
    addl(PLAYER_Y, (uint32_t)d0);
    addl(PLAYER_X, (uint32_t)d1);
    if ((int16_t)(rd16(PLAYER_Y) - 0x159) >= 0) wr16(PLAYER_Y, 0x158);
    d2 = quarter_on((uint16_t)(w(obj, 0x70) - rd16(FLOOR_X)), (uint16_t)(w(obj, 0x74) - rd16(FLOOR_Y)));
    d0 = (int32_t)cosine(d2) * 4;
    d1 = (int32_t)sine(d2) * 0xD;
    addl(O(obj, 0x74), (uint32_t)d0);
    addl(O(obj, 0x70), (uint32_t)d1);
    if ((int16_t)(w(obj, 0x74) - 0x159) >= 0) setw(obj, 0x74, 0x158);
    if ((int16_t)(w(obj, 0x74) - 0x7F) < 0) setw(obj, 0x74, 0x80);
    if ((int16_t)(w(obj, 0x70) - 0x5F) < 0) setw(obj, 0x70, 0x60);
    if ((int16_t)(w(obj, 0x70) - 0x1E1) >= 0) setw(obj, 0x70, 0x1E0);
    wr32(O(obj, 0x47C), 0xFFFFD000u);
    wr32(O(obj, 0x41C), 0xFFFFEE00u);
    wr32(O(obj, 0x5FC), 0xFFFFE000u);
    wr32(O(obj, 0x59C), 0xFFFFE000u);
    addl(O(obj, 0x4DC), rd32(O(obj, 0x47C)));
    addl(O(obj, 0x65C), rd32(O(obj, 0x5FC)));
    addl(O(obj, 0x53C), rd32(O(obj, 0x41C)));
    addl(O(obj, 0x6BC), rd32(O(obj, 0x59C)));
    uint32_t d3 = rd32(O(obj, 0x4DC)), d5 = rd32(O(obj, 0x53C));
    if (!bit8(v_gameFrames + 1, 0)) {
        d3 = rd32(O(obj, 0x65C));
        d5 = rd32(O(obj, 0x6BC));
    }
    uint16_t a0 = HSCROLL, a1 = HSCROLL;
    uint32_t off = 0;
    d2 = (uint16_t)(0x60 - rd16(v_camX));
    d2_w(d2);
    for (int i = 0; i < 12; i++) {
        a1 -= 0x20;
        uint16_t o = (uint16_t)(off >> 16);
        wr16(a0, (uint16_t)(d2 + o));
        wr16(a1, (uint16_t)(d2 - o));
        off += d3;
        a0 += 0x20;
    }
    a0 = a1 = VSCROLL;
    off = 0;
    for (int i = 0; i < 10; i++) {
        a1 -= 4;
        uint16_t o = (uint16_t)(off >> 16);
        wr16(a0, o);
        wr16(a1, (uint16_t)-o);
        off += d5;
        a0 += 4;
    }
}

/* $0579B2. The target (type $48C at $DB20) at ($120, $F8), harmless, the scroll modes (plane A
 * $C, plane B 3) and the raster $6, line 1's first colour black, its $D $400. */
void Force3Target(void)
{
    wr16(FLOOR, 0x48C);
    wr16(FLOOR + 2, 0x100);
    wr8(FLOOR + 0x21, 0);
    wr8(FLOOR + 0x23, 0);
    wr16(FLOOR + 0x10, 0x120);
    wr16(FLOOR + 0x14, 0xF8);
    wr8(0xF7E7, 6);
    wr8(v_scrollModeA, 0xC);
    wr8(v_scrollModeB, 3);
    wr16(0xE320, 0);
    wr16(0xE33A, 0x400);
}

/* $0579F4. The tiles at $9500, 8 longs of $D0D0D0D0 and $DDDDDDDD by turns (the other way on
 * even frames), sent to VRAM $5FE0 (QueueDmaRam), two of them and two colours of line 1 by the
 * frame's parity. */
void Force3ScrollTiles(void)
{
    uint32_t d0 = 0xD0D0D0D0u, d1 = 0xDDDDDDDDu;
    if (!bit8(v_gameFrames + 1, 0)) {
        uint32_t t = d0;
        d0 = d1;
        d1 = t;
    }
    for (uint16_t a0 = TILES; a0 < TILES + 0x20; a0 += 8) {
        wr32(a0, d0);
        wr32((uint16_t)(a0 + 4), d1);
    }
    QueueDmaRam(0x5FE0, 0x94009310u, 0x8F02, TILES);
    if (!bit8(v_gameFrames + 1, 0)) {
        wr16(TILES + 8, 0xF000);
        wr16(TILES + 0x1A, 0xE000);
        wr16(0xE33C, 0x820);
        wr16(0xE33E, 0xE20);
        return;
    }
    wr16(TILES + 0x10, 0xE0);
    wr16(TILES + 2, 0xF0);
    wr16(0xE33C, 0xE00);
    wr16(0xE33E, 0xA00);
}

/* $057A82. The parts' angles from the values at a0 and the angles' history at $9800, parts 2
 * and 3 from the first two, the next byte pushed through the history's first 32 words into
 * the tail at $C856 (four parts), parts 13 and 14 from two more, another pushed through the
 * next 32 into the tail at $CC16, part 1, a half turn on for parts 23 and 24, pushed through
 * the last 36 into the three parts from $CFD6 (the loop leaves d7 at -1, so the masks after
 * it keep every bit, as the 68k's do), part 2 (with the stale high byte of d0, as the 68k),
 * the radii of parts 5-8 and 15-18 from the next byte, then the mirror base turned by +$3BC
 * into +$3BE and the fins' angles from it a quarter turn apart, mirrored. */
void Force3Angles(uint16_t values, uint16_t mask, uint16_t obj)
{
    uint16_t a1 = TRAIL;
    uint16_t d0 = (uint16_t)((rd8(values) << 1) & mask);
    setw(obj, 0x176, d0);
    uint16_t d1 = (uint16_t)(((rd8(O(values, 4)) << 1) + d0) & mask);
    setw(obj, 0x1D6, d1);
    d0 = (uint16_t)(rd8(O(values, 8)) << 1);
    a1 = Force3Chain(a1, 0xC856, d0, mask, &d0);
    d0 = (uint16_t)((((d0 & 0xFF00) | rd8(O(values, 0xC))) << 1) & mask);
    setw(obj, 0x536, d0);
    d1 = (uint16_t)(((rd8(O(values, 0x10)) << 1) + d0) & mask);
    setw(obj, 0x596, d1);
    d0 = (uint16_t)(((d0 & 0xFF00) | rd8(O(values, 0x14))) << 1);
    a1 = Force3Chain(a1, 0xCC16, d0, mask, &d0);
    d0 = (uint16_t)((((d0 & 0xFF00) | rd8(O(values, 0x18))) << 1) & mask);
    setw(obj, 0xB6, d0);
    d0 = (uint16_t)(((((d0 & 0xFF00) | rd8(O(values, 0x1C))) << 1) + 0x80) & mask);
    setw(obj, 0x8F6, d0);
    setw(obj, 0x956, d0);
    uint16_t a2 = 0xCFD6;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 12; j++) {
            d1 = rd16(a1);
            wr16(a1, d0);
            a1 += 2;
            d0 = d1;
        }
        wr16(a2, d0);
        a2 += 0x60;
    }
    mask = 0xFFFF;   /* d7 after the loop */
    d0 = (uint16_t)((((d0 & 0xFF00) | rd8(O(values, 0x20))) << 1) & mask);
    setw(obj, 0x116, d0);
    int16_t s = (int8_t)rd8(O(values, 0x24));
    setw(obj, 0x234, (uint16_t)(w(obj, 0x232) + s));
    setw(obj, 0x294, (uint16_t)(w(obj, 0x292) + s));
    setw(obj, 0x2F4, (uint16_t)(w(obj, 0x2F2) + s));
    setw(obj, 0x354, (uint16_t)(w(obj, 0x352) + s));
    setw(obj, 0x5F4, (uint16_t)(w(obj, 0x5F2) + s));
    setw(obj, 0x654, (uint16_t)(w(obj, 0x652) + s));
    setw(obj, 0x6B4, (uint16_t)(w(obj, 0x6B2) + s));
    setw(obj, 0x714, (uint16_t)(w(obj, 0x712) + s));
    uint16_t d6 = 0x80;
    d0 = (uint16_t)(w(obj, 0x3BE) + w(obj, 0x3BC));
    setw(obj, 0x3BE, d0);
    d0 &= mask;
    setw(obj, 0x3B6, d0);
    setw(obj, 0x776, (uint16_t)(-d0 & mask));
    d0 = (uint16_t)((d0 + d6) & mask);
    setw(obj, 0x416, d0);
    setw(obj, 0x7D6, (uint16_t)(-d0 & mask));
    d0 = (uint16_t)((d0 + d6) & mask);
    setw(obj, 0x476, d0);
    setw(obj, 0x836, (uint16_t)(-d0 & mask));
    d0 = (uint16_t)((d0 + d6) & mask);
    setw(obj, 0x4D6, d0);
    setw(obj, 0x896, (uint16_t)(-d0 & mask));
}

/* $057BCA. The angle d0 (masked) pushed through 32 words of the history at a1, eight at a
 * time, each eighth into a part from `part` by $60 (four of them), a1 after them, d0 the last
 * word pushed out. */
uint16_t Force3Chain(uint16_t history, uint16_t part, uint16_t angle, uint16_t mask, uint16_t *out)
{
    uint16_t d0 = (uint16_t)(angle & mask);
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 8; j++) {
            uint16_t d1 = rd16(history);
            wr16(history, d0);
            history += 2;
            d0 = d1;
        }
        wr16(part, d0);
        part += 0x60;
    }
    *out = d0;
    return history;
}

/* $057BE6. The script (10 angles). */
void Force3Script(uint32_t script, uint16_t obj)
{
    run_script(script, 9, Force3Tween, obj);
}

/* $057C7A. The tween of the 10 values to the frame at a0 in `steps` frames. */
void Force3Tween(uint32_t frame, uint16_t steps, uint16_t obj)
{
    /* by instruction, movea.l, moveq, movea.w, move.w, jmp and AnglesTween */
    cpu_charge_insn(52 + AnglesTweenTime(frame, rd32(O(obj, 0x2FC)), ANIM, steps, 9));
    setw(obj, 0xC, steps);
    AnglesTween(frame, rd32(O(obj, 0x2FC)), ANIM, steps, 9);
}

/* $057C8E. The 10 values set from a0. */
void Force3AnglesSet(uint32_t values)
{
    AnglesSet(values, ANIM, 9);
}

/* $057D86. Type $48C, the target, nothing. */
void Force3TargetNone(uint16_t obj)
{
    (void)obj;
}

/* $057D88. Every $20 frames a shot (type $490, art $E975C, $50 damage) in one of the four
 * slots from $D880 at (+$70, +$74 plus a random -$10..$F). */
void Force3Fire(uint16_t obj)
{
    if (rd16(v_gameFrames) & 0x1F) return;
    uint16_t a0 = SHOT_SLOT, type;
    if (!FreeSlot4(&a0, &type)) return;
    wr16(a0, 0x490);
    wr16(O(a0, 2), 0xE100);
    wr16(O(a0, 0xE), 0x8480);
    wr32(O(a0, 8), 0xE975C);
    wr16(O(a0, 0xC), 0);
    wr8(O(a0, 0x20), 4);
    wr8(O(a0, 0x21), 0x40);
    wr32(O(a0, 0x2C), 0xFC04FC04u);
    wr8(O(a0, 0x23), 0);
    wr16(O(a0, 0x26), 0x50);
    wr16(O(a0, 0x10), w(obj, 0x70));
    wr16(O(a0, 0x14), (uint16_t)((rd16(v_random) & 0x1F) - 0x10 + w(obj, 0x74)));
}

/* $057DF4. Type $490, off screen (y outside $88-$16F, x on screen outside $94-$26B) it is
 * deleted. Hit (bit 7 of +$22, while the spawn delay runs), a health pickup when bit 4 of
 * +$22 is set too, on frames without bits 4 and 6 (big one time in 2, in 8 above the easiest
 * setting), a sound and a spark. Else it homes on the target at 4 and $D. */
void Force3Shot(uint16_t obj)
{
    uint16_t d0 = (uint16_t)(rd16(v_camX) + w(obj, 0x10));
    if ((int16_t)(w(obj, 0x14) - 0x88) < 0 || (int16_t)(w(obj, 0x14) - 0x170) >= 0
        || (int16_t)(d0 - 0x26C) >= 0 || (int16_t)(d0 - 0x94) < 0) {
        set8(O(obj, 2), 4);
        return;
    }
    if ((int16_t)rd16(v_spawnDelay) < 0) {
        int hit = bit8(O(obj, 0x22), 7);
        clr8(O(obj, 0x22), 7);
        if (!hit) {
            d0 = quarter_on((uint16_t)(rd16(FLOOR_X) - w(obj, 0x10)), (uint16_t)(rd16(FLOOR_Y) - w(obj, 0x14)));
            int32_t dy = (int32_t)cosine(d0) * 4, dx = (int32_t)sine(d0) * 0xD;
            addl(O(obj, 0x14), (uint32_t)dy);
            addl(O(obj, 0x10), (uint32_t)dx);
            return;
        }
        int drop = bit8(O(obj, 0x22), 4);
        clr8(O(obj, 0x22), 4);
        if (drop && !(rd16(v_gameFrames) & 0x50)) {
            uint16_t a0, type;
            if (FreeSlot28Down(&a0, &type)) {
                uint16_t mask = 1;
                if (rd16(v_difficulty)) mask = 7;
                wr16(O(a0, 0x10), w(obj, 0x10));
                wr16(O(a0, 0x14), w(obj, 0x14));
                DropHealthMaybe(a0, mask);
            }
        }
    }
    QueueSoundUnless2(0x2F);
    wr32(O(obj, 8), 0xE953C);
    Spark160Self(obj);
}

/* ---- the fourth form ---- */

/* $057EBE. Type $438, once started and set up, beaten means change 8 (never ran), else the
 * flash colours, the eyes (set 18), the x on screen into +$BC, the sweep flag +$3BD off, then
 * the state (the words at $57F1E from $57F36). */
void Force4(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 148 on entry, 128 on leaving) */
    uint32_t c = 12;
    if (!w(obj, 4)) c += 10;
    else if (c += 12 + 12, !w(obj, 8)) c += 10;
    else {
        c += 8 + 16;
        if (bit8(v_flashFlags, 2)) c += 10;
        else if (c += 8 + 16, bit8(v_flashFlags, 1)) c += 10;
        else if (c += 8 + 12, rd16(v_bossHealth)) c += 10;
        else {
            cpu_charge_insn(c + 8 + 4 + 12);
            SevenForceChange(8);
            return;
        }
        cpu_charge_insn(c + 12 + 20);
        FlashColours(FLASH_LIST);
        cpu_charge_insn(4 + 20);
        SevenForceEyes(18);
        setw(obj, 0xBC, (uint16_t)(w(obj, 0x10) + rd16(v_camX)));
        wr8(O(obj, 0x3BD), 0);
        c = 12 + 12 + 12 + 16;
    }
    cpu_charge_insn(c + 12 + 14 + 16 + 8);   /* move.w, movea.w (d8,pc,Xn), adda.l, jmp (a0) */
    BossState(obj, FORM4_STATES, 0x057F36);
}

/* (loc_58002) Ready, state 4 from the script's start, the hit parts itself, +$50 -$20, a fall
 * at 1.125 with the x speed a quarter, a sound, state 4 at once. */
static void ready4(uint16_t obj)
{
    setw(obj, 4, 4);
    script_restart(obj);
    setw(obj, 0x48, obj);
    setw(obj, 0x4A, obj);
    setw(obj, 0x50, 0xFFE0);
    wr32(O(obj, 0x1C), 0x12000);
    wr32(O(obj, 0x18), (uint32_t)((int32_t)rd32(O(obj, 0x18)) >> 2));
    QueueSoundUnless2(0x26);
    Force4State04(obj);
}

/* $057F36. State 0, set up (the metasprite from the tables at $5A0EE, $5A166, $5A184, 30
 * parts, the offsets at $5A1C0, the frames at $5886C), type $438, the place and the speeds'
 * high words from the capsule, the player's box $10, then ready (the code before loc_58002
 * is skipped). */
void Force4Init(uint16_t obj)
{
    setw(obj, 8, 1);
    wr16(v_scratch, 0x300);
    MetaBuildRoot(obj, 29, 0x05A0EE, 0x05A166, 0x05A184, obj);   /* (a4, the object itself) */
    wr32(O(obj, 0x2FC), 0x5A1C0);
    wr32(O(obj, 0x35C), 0x5886C);
    wr16(obj, 0x438);
    setw(obj, 2, 0x8C00);
    setw(obj, 6, 0);
    setw(obj, 0x10, rd16(CAPSULE + 0x10));
    setw(obj, 0x14, rd16(CAPSULE + 0x14));
    setw(obj, 0x18, rd16(CAPSULE + 0x18));
    setw(obj, 0x1C, rd16(CAPSULE + 0x1C));
    wr8(PLAYER_SIZE, 0x10);
    setw(obj, 0x1DE, 2);
    ready4(obj);
}

/* $057FDA. State 2 (never run), the angle turned by the pad, the script at $58786. */
void Force4State02(uint16_t obj)
{
    if (bit8(v_padHeld, 2)) addw(O(obj, 0x56), 2);
    if (bit8(v_padHeld, 3)) addw(O(obj, 0x56), -2);
    setw(obj, 0x56, (uint16_t)(w(obj, 0x56) & 0x1FE));
    Force4Draw(0x058786, obj);
}

/* (loc_5808A) Landing, the next state from the script's start, the second hit part part 22, x
 * $170, +$794 -$240, health $7000, state 8 at once. */
static void land(uint16_t obj)
{
    next_state(obj);
    script_restart(obj);
    setw(obj, 0x4A, 0xCDA0);
    setw(obj, 0x10, 0x170);
    setw(obj, 0x794, 0xFDC0);
    wr16(v_bossHealth, 0x7000);
    wr16(v_bossHealthMax, 0x7000);
    Force4State08(obj);
}

/* $05803C. State 4, rising to y $30, +$50 up to 0, the fall slowed by $1000, the angle back
 * by $C, the script at $58786, there, still, and (with the stage's end flag, else the script
 * goes on, never ran) landing. */
void Force4State04(uint16_t obj)
{
    if ((int16_t)(w(obj, 0x14) - 0x30) >= 0) {
        addw(O(obj, 0x50), 2);
        if ((int16_t)w(obj, 0x50) >= 0) setw(obj, 0x50, 0);
        addl(O(obj, 0x1C), (uint32_t)-0x1000);
        addw(O(obj, 0x56), -0xC);
        Force4Draw(0x058786, obj);
        return;
    }
    next_state(obj);
    setw(obj, 0x50, 0);
    setw(obj, 0x56, 0);
    wr32(O(obj, 0x18), 0);
    wr32(O(obj, 0x1C), 0);
    if (!rd8(STAGE_END)) {    /* never ran */
        Force4Draw(0x058786, obj);
        return;
    }
    land(obj);
}

/* $05807A. State 6, the script at $58786 until the stage's end flag, then landing. */
void Force4State06(uint16_t obj)
{
    if (!rd8(STAGE_END)) {
        Force4Draw(0x058786, obj);
        return;
    }
    land(obj);
}

/* $0580B6. State 8, +$794 (a y) down at 7.5 a frame (the script at $58790) to the floor, then
 * the hit parts parts 9 and 22 on the floor, the script from its start, a sound, the boxes
 * (the list at $1BF56), state $A at once. */
void Force4State08(uint16_t obj)
{
    addl(O(obj, 0x794), 0x78000);
    if (Force4AboveFloor(w(obj, 0x794))) {
        Force4Draw(0x058790, obj);
        return;
    }
    next_state(obj);
    Force4HitPartsFloor(0xC980, 0xCDA0, obj);
    script_restart(obj);
    QueueSoundUnless2(0xC2);
    ObjectsBoxes(0x01BF56);
    Force4State0A(obj);
}

/* (loc_5847C) The second hit part on the floor, then the frame. */
static void draw_grounded(uint32_t script, uint16_t obj)
{
    uint16_t d6 = Force4FloorY();
    wr16(O(w(obj, 0x4A), 0x14), d6);
    Force4Draw(script, obj);
}

/* $058102. State $A, the script at $5879E (grounded) over, the four legs to the floor
 * (+$3BC $F), the script from its start, bit 0 of +2, a sound, state $C at once. */
void Force4State0A(uint16_t obj)
{
    if ((int16_t)w(obj, 0x58) >= 0) {
        draw_grounded(0x05879E, obj);
        return;
    }
    next_state(obj);
    wr8(O(obj, 0x3BC), 0xF);
    script_restart(obj);
    set8(O(obj, 2), 0);
    QueueSoundUnless2(0x39);
    Force4State0C(obj);
}

/* $058136. State $C, the script at $587B0 (grounded) over, the flash flags cleared, the timer
 * on, the input script 0, the camera's range $40 wider, the hover. */
void Force4State0C(uint16_t obj)
{
    if ((int16_t)w(obj, 0x58) >= 0) {
        draw_grounded(0x0587B0, obj);
        return;
    }
    wr8(v_flashFlags, 0);
    clr8(v_timerStop, 0);
    wr16(v_inputScript, 0);
    addw(v_camMinX, -0x40);
    addw(v_camMaxX, 0x40);
    Force4Hover(obj);
    Force4HoverScript(obj);
}

/* $058162. The hover, state $E from the script's start, the legs to the floor, the hit parts
 * parts 9 and 31 on the floor. */
void Force4Hover(uint16_t obj)
{
    setw(obj, 4, 0xE);
    script_restart(obj);
    wr8(O(obj, 0x3BC), 0xF);
    Force4HitPartsFloor(0xC980, 0xCF80, obj);
}

/* (loc_581E0) One of the eight hover scripts (the table at $5820C) by the random number into
 * +$41C (a sound for the first), the script from its start, the frame. */
void Force4HoverScript(uint16_t obj)
{
    script_restart(obj);
    uint16_t d1 = (uint16_t)(rd16(v_random) & 0x1C);
    if (!d1) QueueSoundUnless2(0x39);
    wr32(O(obj, 0x41C), rom32(HOVER_SCRIPTS + d1));
    draw_grounded(rd32(O(obj, 0x41C)), obj);
}

/* (loc_5822C) The dive, state $10 from the script's start, no legs to the floor, up at 6 and
 * 5 the way it faces, the hit parts itself, the shots' flag, the claws' pieces (the list at
 * $582A0) flying, state $10 at once. */
static void dive_start(uint16_t obj)
{
    setw(obj, 4, 0x10);
    script_restart(obj);
    wr8(O(obj, 0x3BC), 0);
    wr32(O(obj, 0x1C), 0xFFFA0000u);
    Force4SetSpeedX(0xFFFB0000u, obj);
    Force1HitParts(obj, obj, obj);
    wr16(0x8066, 0x8000);
    Force1PiecesFly(0x0582A0, obj);
    Force4State10(obj);
}

/* (loc_58332) The fire, state $14 from the script's start, the hit parts part 22 on the
 * floor, that leg to the floor, a sound, one of eight sets (the table at $583D2, by the
 * random number, the first above the easiest setting only) of two speeds and an angle, a shot
 * of 64 frames, state $14 at once. */
static void fire_start(uint16_t obj)
{
    setw(obj, 4, 0x14);
    script_restart(obj);
    Force4HitPartsFloor(0xCDA0, 0xCDA0, obj);
    wr8(O(obj, 0x3BC), 4);
    QueueSoundUnless2(0xDC);
    uint16_t d0 = (uint16_t)(rd16(v_random) & 0x1C);
    if (!rd16(v_difficulty)) d0 = 0;    /* never ran */
    uint32_t set = rom32(FIRE_SETS + d0);
    Force4Fire(rom32(set + 4), rom32(set), 64, rom16(set + 8), obj);
    Force4State14(obj);
}

/* $05818C. State $E, the hover, the script at +$41C (grounded), over, it faces the player and
 * chooses, within $A0 on screen x $E0-$21F the fire, else by a random bit the dive with the
 * pull $1800 ($B00 from $C0 away, on the easiest setting only every eighth frame, never
 * ran), or another hover script. */
void Force4State0E(uint16_t obj)
{
    if ((int16_t)w(obj, 0x58) >= 0) {
        draw_grounded(rd32(O(obj, 0x41C)), obj);
        return;
    }
    uint16_t d0 = Force1FacePlayer(obj);
    if ((int16_t)(d0 - 0xA0) < 0 && (int16_t)(w(obj, 0xBC) - 0xE0) >= 0 && (int16_t)(w(obj, 0xBC) - 0x220) < 0) {
        fire_start(obj);
        return;
    }
    if (!bit8(v_random, 0)) {
        Force4HoverScript(obj);
        return;
    }
    setw(obj, 0x11C, 0x1800);
    int pull = 1;
    if (!rd16(v_difficulty) && (rd16(v_gameFrames) & 7)) pull = 0;    /* never ran */
    if (pull && (int16_t)(d0 - 0xC0) >= 0) setw(obj, 0x11C, 0xB00);
    dive_start(obj);
}

/* $05826E. State $10, the dive, without the script's flag 0 the fall gains $4000, the script
 * at $58826, and the x speed pulled by +$11C toward 0 (as a long). With it, the claws
 * state $12 from the flags, the claw's leg to the floor (+$3BC 1), the hit parts part 9 on
 * the floor, the pieces stopped (the list at $582B8), the claw's boxes, a sound, state $12
 * at once. */
void Force4State10(uint16_t obj)
{
    if (!take_flag(obj, 0)) {
        addl(O(obj, 0x1C), 0x4000);
        Force4Draw(0x058826, obj);
        uint32_t d0 = w(obj, 0x11C);
        if ((int16_t)w(obj, 0x18) < 0) addl(O(obj, 0x18), d0);
        else addl(O(obj, 0x18), (uint32_t)-(int32_t)d0);
        return;
    }
    next_state(obj);
    wr8(O(obj, 0x23E), 0);
    wr8(O(obj, 0x3BC), 1);
    Force4HitPartsFloor(0xC980, 0xC980, obj);
    Force1PiecesStop(0x0582B8, 0);
    Force4BoxesClaw();
    QueueSoundUnless2(0xC2);
    Force4State12(obj);
}

/* $0582F4. State $12, the claws, the script at $58826 (grounded) with the flags' legs to the
 * floor, over, the hover. */
void Force4State12(uint16_t obj)
{
    if ((int16_t)w(obj, 0x58) < 0) {
        Force4Hover(obj);
        Force4HoverScript(obj);
        return;
    }
    Force4ClawFlags(obj);
    draw_grounded(0x058826, obj);
}

/* $05830A. The script's low flags or'd into the legs to the floor. */
void Force4ClawFlags(uint16_t obj)
{
    wr8(O(obj, 0x3BC), (uint8_t)(rd8(O(obj, 0x3BC)) | (rd8(O(obj, 0x23E)) & 0xF)));
}

/* $058318. The x speed, the other way when facing left. */
void Force4SetSpeedX(uint32_t speed, uint16_t obj)
{
    if (w(obj, 0x54)) speed = (uint32_t)-(int32_t)speed;
    wr32(O(obj, 0x18), speed);
}

/* $058326. The claws' boxes (the list at $1BF64). */
void Force4BoxesClaw(void)
{
    ObjectsBoxes(0x01BF64);
}

/* $058384. State $14, the fire, the script's flag 7 means state $16, flag 0 the hit parts part
 * 9 on the floor and that leg down, flag 1 part 15 and the two legs, the sweep, the script at
 * $58848. */
void Force4State14(uint16_t obj)
{
    if (take_flag(obj, 7)) {
        Force4State16Start(obj);
        return;
    }
    if (take_flag(obj, 0)) {
        Force4HitPartsFloor(0xC980, 0xC980, obj);
        wr8(O(obj, 0x3BC), 1);
    }
    if (take_flag(obj, 1)) {
        Force4HitPartsFloor(0xCBC0, 0xCBC0, obj);
        wr8(O(obj, 0x3BC), 3);
    }
    wr8(O(obj, 0x3BD), 1);
    Force4Draw(0x058848, obj);
}

/* (loc_5841A) State $16, the next state, the legs to the floor, the hit parts parts 9 and 31
 * on the floor, state $16 at once. */
void Force4State16Start(uint16_t obj)
{
    next_state(obj);
    wr8(O(obj, 0x3BC), 0xF);
    Force4HitPartsFloor(0xC980, 0xCF80, obj);
    Force4State16(obj);
}

/* $058430. State $16, the script at $58848 over means the angle 0 and the hover, the sweep. */
void Force4State16(uint16_t obj)
{
    if ((int16_t)w(obj, 0x58) < 0) {
        setw(obj, 0x56, 0);
        Force4Hover(obj);
        Force4HoverScript(obj);
        return;
    }
    wr8(O(obj, 0x3BD), 1);
    Force4Draw(0x058848, obj);
}

/* $05844E. Whether y is above the floor's y from the camera (N, negative, or under it). */
int Force4AboveFloor(uint16_t y)
{
    if ((int16_t)y < 0) return 1;
    uint16_t d6 = Force4FloorY();
    return (int16_t)(y - d6) < 0;
}

/* $058460. The floor's y, $12A under the camera's top. */
uint16_t Force4FloorY(void)
{
    return (uint16_t)(rd16(v_camY) - 0xE200 + 0x12A);
}

/* $05846E. The hit parts, the second on the floor. */
void Force4HitPartsFloor(uint16_t first, uint16_t second, uint16_t obj)
{
    Force1HitParts(first, second, obj);
    wr16(O(second, 0x14), Force4FloorY());
}

/* $058486. The frame, the script, the angles, the metasprite on screen, then the legs whose
 * bits are in +$3BC (parts 9, 15, 22, 31) to the floor. */
void Force4Draw(uint32_t script, uint16_t obj)
{
    Force4Script(script, obj);
    Force4Angles(ANIM, 0x1FE, obj);
    MetaUpdate(obj, 28);
    uint16_t d6 = Force4FloorY();
    if (bit8(O(obj, 0x3BC), 0)) Force4LegToFloor(0xC980, d6);
    if (bit8(O(obj, 0x3BC), 1)) Force4LegToFloor(0xCBC0, d6);
    if (bit8(O(obj, 0x3BC), 2)) Force4LegToFloor(0xCDA0, d6);
    if (bit8(O(obj, 0x3BC), 3)) Force4LegToFloor(0xCF80, d6);
}

/* $0584DC. A leg's end to the floor's y, its radius +$74 by the move. */
void Force4LegToFloor(uint16_t leg, uint16_t floor_y)
{
    int16_t d0 = (int16_t)rd16(O(leg, 0x14));
    wr16(O(leg, 0x14), floor_y);
    d0 = (int16_t)(d0 - floor_y);
    wr16(O(leg, 0x74), (uint16_t)(rd16(O(leg, 0x74)) - d0));
}

/* a word of the values as an angle, the value over 128 (its low bits kept below the point) */
static uint32_t word_angle(uint16_t values, uint16_t off)
{
    return asr7((uint32_t)rd16(O(values, off)) << 16);
}

/* $0584EC. The parts' angles from the values at a0 (bytes doubled, or words over 128 summed
 * down each limb with their fractions), the head and neck, the two arms (a quarter turn back
 * for the claws), the wings in threes about $1E0, the radii of parts 1 and 2 from a byte,
 * the sweep +$3BD turns the mirror by the last value over 64, else clears it. */
void Force4Angles(uint16_t values, uint16_t mask, uint16_t obj)
{
    uint32_t d0, d1;
    uint16_t d2;
    setw(obj, 0xB6, (uint16_t)((rd8(values) << 1) & mask));
    setw(obj, 0x116, (uint16_t)((rd8(O(values, 4)) << 1) & mask));
    d1 = (uint16_t)((rd8(O(values, 8)) << 1) & mask);
    setw(obj, 0x176, (uint16_t)d1);
    setw(obj, 0x1D6, (uint16_t)d1);
    setw(obj, 0x236, (uint16_t)((rd8(O(values, 0xC)) << 1) & mask));
    d0 = swap32(word_angle(values, 0x10));
    d0 = (d0 & 0xFFFF0000u) | ((d0 & 0xFFFF) & mask);
    setw(obj, 0x296, (uint16_t)d0);
    setw(obj, 0x2F6, (uint16_t)d0);
    d0 = swap32(d0);
    d1 = swap32(word_angle(values, 0x14) + d0);
    d1 = (d1 & 0xFFFF0000u) | ((d1 & 0xFFFF) & mask);
    setw(obj, 0x356, (uint16_t)d1);
    setw(obj, 0x3B6, (uint16_t)d1);
    d1 = swap32(d1);
    d0 = swap32(word_angle(values, 0x18) + d1);
    setw(obj, 0x416, (uint16_t)(d0 & mask));
    setw(obj, 0x476, (uint16_t)((rd8(O(values, 0x1C)) << 1) & mask));
    d0 = swap32(word_angle(values, 0x20));
    d0 = (d0 & 0xFFFF0000u) | ((d0 & 0xFFFF) & mask);
    setw(obj, 0x4D6, (uint16_t)d0);
    setw(obj, 0x536, (uint16_t)d0);
    d0 = swap32(d0);
    d1 = swap32(word_angle(values, 0x24) + d0);
    d1 = (d1 & 0xFFFF0000u) | ((d1 & 0xFFFF) & mask);
    setw(obj, 0x596, (uint16_t)d1);
    setw(obj, 0x5F6, (uint16_t)d1);
    d1 = swap32(d1);
    d0 = swap32(word_angle(values, 0x28) + d1);
    setw(obj, 0x656, (uint16_t)(d0 & mask));
    d0 = swap32(word_angle(values, 0x2C));
    d0 = (d0 & 0xFFFF0000u) | ((d0 & 0xFFFF) & mask);
    setw(obj, 0x6B6, (uint16_t)d0);
    d2 = (uint16_t)(((uint16_t)d0 - 0x40) & mask);
    setw(obj, 0x716, d2);
    d0 = swap32(d0);
    d1 = swap32(word_angle(values, 0x30) + d0);
    d1 = (d1 & 0xFFFF0000u) | ((d1 & 0xFFFF) & mask);
    setw(obj, 0x776, (uint16_t)d1);
    setw(obj, 0x7D6, (uint16_t)d1);
    d1 = swap32(d1);
    d0 = swap32(word_angle(values, 0x34) + d1);
    setw(obj, 0x836, (uint16_t)(d0 & mask));
    d0 = swap32(word_angle(values, 0x38));
    d0 = (d0 & 0xFFFF0000u) | ((d0 & 0xFFFF) & mask);
    setw(obj, 0x896, (uint16_t)d0);
    d2 = (uint16_t)(((uint16_t)d0 - 0x40) & mask);
    setw(obj, 0x8F6, d2);
    d2_w(d2);
    d0 = swap32(d0);
    d1 = swap32(word_angle(values, 0x3C) + d0);
    d1 = (d1 & 0xFFFF0000u) | ((d1 & 0xFFFF) & mask);
    setw(obj, 0x956, (uint16_t)d1);
    setw(obj, 0x9B6, (uint16_t)d1);
    d1 = swap32(d1);
    d0 = swap32(word_angle(values, 0x40) + d1);
    setw(obj, 0xA16, (uint16_t)(d0 & mask));
    d0 = word_angle(values, 0x44);
    d1 = swap32(0x1E00000u + d0);
    d1 = (d1 & 0xFFFF0000u) | ((d1 & 0xFFFF) & mask);
    setw(obj, 0xA76, (uint16_t)d1);
    d1 = swap32(swap32(d1) + d0);
    d1 = (d1 & 0xFFFF0000u) | ((d1 & 0xFFFF) & mask);
    setw(obj, 0xAD6, (uint16_t)d1);
    d1 = swap32(swap32(d1) + d0);
    setw(obj, 0xB36, (uint16_t)(d1 & mask));
    int16_t s = (int8_t)rd8(O(values, 0x48));
    setw(obj, 0xB4, (uint16_t)(w(obj, 0xB2) + s));
    setw(obj, 0x114, (uint16_t)(w(obj, 0x112) + s));
    if (!rd8(O(obj, 0x3BD))) {
        wr16(O(values, 0x4C), 0);
        return;
    }
    setw(obj, 0x56, (uint16_t)(((int16_t)rd16(O(values, 0x4C)) >> 6) & mask));
}

/* $0586BA. The script (20 angles, 21 with the sweep). */
void Force4Script(uint32_t script, uint16_t obj)
{
    run_script(script, (uint16_t)(rd8(O(obj, 0x3BD)) ? 20 : 19), Force4Tween, obj);
}

/* $058756. The tween of the 20 (21) values to the frame at a0 in `steps` frames. */
void Force4Tween(uint32_t frame, uint16_t steps, uint16_t obj)
{
    uint16_t n = (uint16_t)(rd8(O(obj, 0x3BD)) ? 20 : 19);
    /* by instruction, movea.l, moveq, tst.b, beq.s (or addq.w), movea.w, move.w, jmp and
     * AnglesTween (the fit was 5,282) */
    cpu_charge_insn((n == 20 ? 76 : 74) + AnglesTweenTime(frame, rd32(O(obj, 0x2FC)), ANIM, steps, n));
    setw(obj, 0xC, steps);
    AnglesTween(frame, rd32(O(obj, 0x2FC)), ANIM, steps, n);
}

/* $0589E8. A shot (type $488, art $E90C2) in a free slot, its layer 4 under part 29's, at
 * angle `angle` (mirrored facing left, `drift` the other way) at 32 a frame, `life` frames,
 * then `drift` and `pull` added to its speeds each frame (none on the easiest setting, never
 * ran). */
void Force4Fire(uint32_t pull, uint32_t drift, uint16_t life, uint16_t angle, uint16_t obj)
{
    if (w(obj, 0x54)) {
        angle = (uint16_t)((0x100 - angle) & 0x1FE);
        drift = (uint32_t)-(int32_t)drift;
    }
    uint16_t a0, type;
    if (!FreeSlot28Down(&a0, &type)) return;
    wr16(a0, 0x488);
    wr16(O(a0, 2), 0xC100);
    wr16(O(a0, 0xE), 0x480);
    wr32(O(a0, 8), 0xE90C2);
    wr8(O(a0, 0x20), (uint8_t)(rd8(O(obj, 0xB00)) - 4));
    wr32(O(a0, 0x1C), (uint32_t)((int32_t)cosine(angle) << 5));
    wr32(O(a0, 0x18), (uint32_t)((int32_t)sine(angle) << 5));
    wr16(O(a0, 0x48), life);
    if (!rd16(v_difficulty)) {    /* never ran */
        pull = 0;
        drift = 0;
    }
    wr32(O(a0, 0x4C), drift);
    wr32(O(a0, 0x50), pull);
}

/* $058A5E. Type $488, while its frames count it rides part 13's hand, jittered, shown on odd
 * frames, with sparks (the effect at $2AF1E) every eighth frame flying off at random, at
 * their end a sound and its own picture and boxes ($C7 damage). Flying, under the floor it
 * stops and rises at 4 (sparks), off screen (y under $80, x on screen outside $94-$26B) it is
 * deleted, hit (bit 7 of +$22 while the spawn delay runs) it sparks (a big pickup with bit 4
 * too, and its speeds halved the other way, never ran), else its attribute cycles (the
 * table at $58BA2), the drift and pull act, and on even frames a trail (the effect at
 * $2AC32) at a jitter, moving the other way. */
void Force4Shot(uint16_t obj)
{
    if ((int16_t)w(obj, 0x48) >= 0) {
        addw(O(obj, 0x48), -1);
        if ((int16_t)w(obj, 0x48) >= 0) {
            setw(obj, 0x10, (uint16_t)((rd8(v_random) & 0xF) - 8 + rd16(GRAB_X)));
            setw(obj, 0x14, (uint16_t)((rd8(v_random + 1) & 0xF) - 8 + rd16(GRAB_Y)));
            set8(O(obj, 2), 7);
            if (!bit8(v_gameFrames + 1, 0)) clr8(O(obj, 2), 7);
            if (rd16(v_gameFrames) & 7) return;
            uint16_t a0, type;
            if (!FreeSlot28Down(&a0, &type)) return;
            SpawnEffect(a0, 0x02AF1E);
            wr16(O(a0, 0x10), w(obj, 0x10));
            wr16(O(a0, 0x14), w(obj, 0x14));
            wr8(O(a0, 0x20), rd8(O(obj, 0x20)));
            uint16_t d5 = (uint16_t)(rd16(v_random) & 0x1FE);
            wr32(O(a0, 0x1C), (uint32_t)((int32_t)cosine(d5) << 5));
            wr32(O(a0, 0x18), (uint32_t)((int32_t)sine(d5) << 5));
            return;
        }
        QueueSoundUnless2(0xCB);
        setw(obj, 2, 0x8D00);
        setw(obj, 8, 0xA00);
        setw(obj, 0xA, 0xF4F4);
        wr8(O(obj, 0x21), 0x40);
        wr32(O(obj, 0x2C), 0xFA06FA06u);
        setw(obj, 0x26, 0xC7);
    }
    uint16_t d0 = Force4FloorY();
    if ((int16_t)(d0 - w(obj, 0x14)) < 0) {
        wr32(O(obj, 0x18), 0);
        wr32(O(obj, 0x1C), 0xFFFC0000u);
    } else {
        d0 = (uint16_t)(rd16(v_camX) + w(obj, 0x10));
        if ((int16_t)(w(obj, 0x14) - 0x80) < 0 || (int16_t)(d0 - 0x26C) >= 0 || (int16_t)(d0 - 0x94) < 0) {
            set8(O(obj, 2), 4);
            return;
        }
        if ((int16_t)rd16(v_spawnDelay) < 0) {
            int hit = bit8(O(obj, 0x22), 7);
            clr8(O(obj, 0x22), 7);
            if (!hit) {
                setw(obj, 0xE, rom16(SHOT_ATTRS + ((rd16(v_gameFrames) << 1) & 6)));
                addl(O(obj, 0x18), rd32(O(obj, 0x4C)));
                addl(O(obj, 0x1C), rd32(O(obj, 0x50)));
                if (bit8(v_gameFrames + 1, 0)) return;
                uint16_t a0, type;
                if (!FreeSlot28Down(&a0, &type)) return;
                SpawnEffect(a0, 0x02AC32);
                wr16(O(a0, 0x10), (uint16_t)((rd8(v_random) & 0xF) - 8 + w(obj, 0x10)));
                wr16(O(a0, 0x14), (uint16_t)((rd8(v_random + 1) & 0xF) - 8 + w(obj, 0x14)));
                wr8(O(a0, 0x20), rd8(O(obj, 0x20)));
                wr32(O(a0, 0x18), (uint32_t)-(int32_t)rd32(O(obj, 0x18)));
                wr32(O(a0, 0x1C), (uint32_t)-(int32_t)rd32(O(obj, 0x1C)));
                return;
            }
            int drop = bit8(O(obj, 0x22), 4);    /* never ran from here */
            clr8(O(obj, 0x22), 4);
            if (drop) {
                uint16_t a0, type;
                if (FreeSlot28Down(&a0, &type)) {
                    wr16(O(a0, 0x10), w(obj, 0x10));
                    wr16(O(a0, 0x14), w(obj, 0x14));
                    DropHealthBigAt(a0);
                }
            }
        }
        wr32(O(obj, 0x18), (uint32_t)-((int32_t)rd32(O(obj, 0x18)) >> 1));
        wr32(O(obj, 0x1C), (uint32_t)-((int32_t)rd32(O(obj, 0x1C)) >> 1));
    }
    wr16(v_shakeLevelA, 3);
    wr32(O(obj, 8), 0xE953C);
    Spark160Self(obj);
}
