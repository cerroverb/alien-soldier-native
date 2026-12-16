/* Z-Leo (stage 24's boss, object type $3F8 at $C620, $051AD6-$0537A7), a lion of 15 metasprite
 * parts (the slots after it, placed by the shared code at $343CE from the values at $9400 that
 * its scripts animate, the legs' angles summed down each limb), three columns of flames
 * ($CDA0-$D0A0) and two claws ($D100-$D2E0) placed from the body, a floor (type $40C at $DB20,
 * its y at $DB34) that the H-interrupt effect $54 bends (the table at $9E00) and whose rows are
 * drawn as the camera rises, it crouches, roars, fires (type $468) and sends orbiters (type
 * $46C) round the body. The death sequence and the states after $26 never run in the recorded
 * play. The dead variants of its code at $50FA6, $515AE, $51842 and $53500 (types $3EC, $3F0,
 * $3F4, $3FC), kept as bytes by the disassembler, are not ported. Alien Soldier's own code,
 * ported instruction by instruction. */
#include "game.h"

#define SINE 0x01B514u
#define BOSS 0xC620u                /* the boss's slot */
#define ANIM 0x9400u                /* 14 entries of a value (a byte, high) and its delta (words) */
#define ROWS 0x9600u                /* word, the floor's rows drawn (by 2), +2 the last camera y */
#define ROW_DESC 0x9604u            /* 12 bytes, a chunk list built here */
#define HINT_TABLE 0x9E00u          /* the H-interrupt effect $54's registers */
#define HIT_FLAG 0x9500u            /* word, cleared each frame after the state */
#define FLOOR 0xDB20u               /* type $40C, its y at +$14, its y speed at +$1C */
#define FLOOR_Y 0xDB34u
#define FLOOR_SPEED 0xDB3Cu
#define VALKIRIE 0xDB80u            /* type $354 at the death */
#define PLAYER_X 0xA410u            /* the player object's x and y, its +$E */
#define PLAYER_Y 0xA414u
#define PLAYER_ATTR 0xA40Eu
#define STAGE_FLAGS 0x8245u         /* byte, bit 0 set at the start, bit 2 at the death */
#define LINE0 0xE302u               /* palette line 0 from its colour 1, line 1's, line 3's */
#define LINE1 0xE322u
#define LINE3 0xE362u
#define EYE_COLOUR 0xE37Eu          /* palette line 3's last colour */
#define FLAMES 0xCDA0u              /* three columns of three, type $10 */
#define CLAWS 0xD100u               /* two of three, type $10 */
#define CLAW2 0xD220u
/* the boss's slot keeps its state in the parts' spare words, named by offset from it */
#define TIMER 0x11Cu
#define TIMER2 0x11Eu
#define SCRIPT_FLAGS 0x23Eu         /* byte, the script's $80 entries */
#define SCRIPT_STEPS 0x29Cu
#define BASE_X 0x2FCu               /* words, the body's base position */
#define BASE_Y 0x35Cu
#define FIRE_ANGLE 0x296u           /* the part whose angle aims the shots */
#define FIRE_X 0x250u               /* its position */
#define FIRE_Y 0x254u
#define TINT0 0x4DCu                /* words, the tints' steps and colours, for lines 0, 1, 3 */
#define TINT0_WHICH 0x4DEu
#define TINT1 0x53Cu
#define TINT1_WHICH 0x53Eu
#define TINT3 0x59Cu
#define TINT3_WHICH 0x59Eu
#define RISE 0x41Cu                 /* long, the death's rise */
#define SCRIPT 0x3BCu               /* long, the attack's script */
#define PATTERN 0x47Eu              /* word, the attack chosen (by 4) */
#define RISING 0x47Cu               /* byte, the death's rise, plane B's y not followed */
#define FLAME_X 0x5B0u              /* words, the flames' base */
#define FLAME_Y 0x5B4u
#define STATES 0x051B82u            /* by +4, words from $51BBC */
#define FRAMES 0x052D68u            /* the scripts' frames, 14 bytes each, after the base bytes */
#define CLAW_TABLE 0x0528C8u        /* the claw's pictures by quarters */

static uint16_t w(uint16_t obj, uint16_t off) { return rd16((uint16_t)(obj + off)); }
static void setw(uint16_t obj, uint16_t off, uint16_t v) { wr16((uint16_t)(obj + off), v); }
static void addw(uint16_t a, int16_t v) { wr16(a, (uint16_t)(rd16(a) + v)); }
static void addl(uint16_t a, uint32_t v) { wr32(a, rd32(a) + v); }
static void next_state(uint16_t obj) { addw((uint16_t)(obj + 4), 2); }
static int16_t sine(int16_t at) { return (int16_t)rom16(SINE + (uint32_t)(int32_t)at); }
static void d2_w(uint16_t v) { reg_d2 = (reg_d2 & 0xFFFF0000u) | v; }   /* move.w ...,d2 */
static uint16_t part(uint16_t obj, uint16_t off) { return (uint16_t)(obj + off); }

/* a tint step toward 0 and the colours from their copies (loc_51AFE's three) */
static void tint_step(uint16_t obj, uint16_t steps, uint16_t which, uint16_t count, uint16_t pal)
{
    /* by instruction, move.w, beq.s, bpl.s with subq.w, or addq.w and bra.s, the rest to the jsr */
    int16_t d0 = (int16_t)w(obj, steps);
    if (!d0) { cpu_charge_insn(12 + 10); return; }
    cpu_charge_insn(76 + (d0 >= 0 ? 14 : 22));
    if (d0 >= 0) d0--;
    else d0++;
    setw(obj, steps, (uint16_t)d0);
    TintColours((uint16_t)d0, count, w(obj, which), pal);
}

/* $051AD6. The type's routine, once started and set up, when the boss's health is gone (no
 * flash on) the death starts (state 6, run at once), else the three tints and the flash, then
 * the state, and the hit flag cleared. */
void ZLeo(uint16_t obj)
{
    /* charged by instruction, paid before each call (the fit was 164 on entry, 52 on leaving) */
    uint32_t c = 12;
    if (!w(obj, 4)) c += 10;
    else if (c += 12 + 12, !w(obj, 8)) c += 10;
    else {
        c += 12 + 16;
        if (bit8(v_flashFlags, 2)) c += 10;
        else if (c += 8 + 16, bit8(v_flashFlags, 1)) c += 10;
        else if (c += 8 + 12, rd16(v_bossHealth)) c += 12;
        else {
            cpu_charge_insn(c + 10);
            ZLeoDeathStart(obj);
            return;
        }
        cpu_charge_insn(c);
        tint_step(obj, TINT0, TINT0_WHICH, 14, LINE0);
        tint_step(obj, TINT1, TINT1_WHICH, 30, LINE1);
        tint_step(obj, TINT3, TINT3_WHICH, 14, LINE3);
        cpu_charge_insn(20);
        FlashColoursDefault();
        c = 0;
    }
    cpu_charge_insn(c + 18);
    ZLeoState(obj);
    cpu_charge_insn(16 + 16);
    wr16(HIT_FLAG, 0);
}

/* $051B72. The state's routine (the words at $51B82 from $51BBC). */
void ZLeoState(uint16_t obj)
{
    BossState(obj, STATES, 0x051BBC);
}

/* $051BBE. State 0, once the stage timer runs, every other object cleared, the H-interrupt
 * effect $54 on the layout $18, the camera locked, the tiles rebased, the floor, its table,
 * the stage's chunks (the list at $52892, patched), the screen to draw a row a frame. */
void ZLeoState00(uint16_t obj)
{
    if (rd16(v_stageTimer)) return;
    next_state(obj);
    set8(STAGE_FLAGS, 0);
    ClearObjectsBut(0x3F8, 0);
    wr16(v_hintEffect, 0x54);
    wr16(v_hintState, 0);
    wr16(v_scrollLayout, 0x18);
    set8(v_cameraLock, 7);
    set8(v_cameraLock, 6);
    RebaseTiles(0x4520, 0xA000, 5);
    ZLeoFloorSpawn();
    ZLeoHintTable();
    ZLeoChunks();
    wr32(v_rowPlane, 0x011316);
    wr16(v_rowX, 0);
    wr16(v_rowY, 0xF600);
    wr16(v_rowCount, 0x1F);
}

/* $051C32. State 2, the floor's table, a row a frame, when the rows are done the metasprite set
 * up (the tables at $355A4, $355E4, $355F4, 15 parts), its tiles, the camera at (0, $100), the
 * flames (type $10, three columns from $CDA0, the last of each the picture $ED3BE) and the
 * claws (six from $D100), the boxes (the list at $1BEB4), then state $10 with the body at
 * ($120, $1E0), $1C0 frames, a sound, state $10 run at once. */
void ZLeoState02(uint16_t obj)
{
    ZLeoHintTable();
    DrawNextRow();
    if (!((int16_t)rd16(v_rowCount) < 0)) return;
    setw(obj, 8, 1);
    wr16(v_scratch, 0x380);
    MetaBuildRoot(obj, 15, 0x0355A4, 0x0355E4, 0x0355F4, obj);   /* (a4, the object itself) */
    wr16(obj, 0x3F8);
    setw(obj, 2, 0xC00);
    OffsetTiles(0x2020, 0x6000, 0x280, 31);
    RebaseTiles(0x2080, 0xE000, 3);
    static const uint16_t clear_hi[16] = { 0x2080, 0x2082, 0x2088, 0x208A, 0x2090, 0x2092, 0x2098, 0x209A,
                                           0x20E4, 0x20E6, 0x20EC, 0x20EE, 0x20F4, 0x20F6, 0x20FC, 0x20FE };
    for (int i = 0; i < 16; i++) wr16(clear_hi[i], rd16(clear_hi[i]) & 0x7FFF);
    wr16(ROWS, 0);
    wr16(v_camX, 0);
    wr16(v_camY, 0x100);
    wr16(ROWS + 2, 0x100);
    set8(v_cameraLock, 7);
    set8(v_cameraLock, 6);
    d2_w(0x4B80);
    uint16_t a0 = FLAMES;
    for (int col = 0; col < 3; col++) {
        uint8_t layer = 16;
        for (int i = 0; i < 3; i++) {
            wr16(a0, 0x10);
            wr16((uint16_t)(a0 + 2), 0xC000);
            wr16((uint16_t)(a0 + 0xE), 0x4B80);
            wr8((uint16_t)(a0 + 0x20), layer);
            layer -= 4;
            wr32((uint16_t)(a0 + 8), 0x0ED3B8);
            a0 += 0x60;
        }
    }
    wr32(part(obj, 0x848), 0x0ED3BE);
    wr32(part(obj, 0x968), 0x0ED3BE);
    wr32(part(obj, 0xA88), 0x0ED3BE);
    for (a0 = CLAWS; a0 <= CLAWS + 5 * 0x60; a0 += 0x60) {
        wr16(a0, 0x10);
        wr16((uint16_t)(a0 + 2), 0xC000);
        wr16((uint16_t)(a0 + 0xE), 0x4B80);
        wr8((uint16_t)(a0 + 0x20), 80);
    }
    wr32(part(obj, 0xAE8), 0x0ED478);
    wr32(part(obj, 0xB48), 0x0ED39A);
    wr32(part(obj, 0xBA8), 0x0ED394);
    wr32(part(obj, 0xC08), 0x0ED478);
    wr32(part(obj, 0xC68), 0x0ED39A);
    wr32(part(obj, 0xCC8), 0x0ED394);
    clr8(part(obj, 0xAEE), 3);
    clr8(part(obj, 0xB4E), 3);
    clr8(part(obj, 0xBAE), 3);
    wr8(part(obj, 0xB60), 0x4C);
    wr8(part(obj, 0xC80), 0x4C);
    ObjectsBoxes(0x01BEB4);
    wr32(part(obj, BASE_X), 0);
    wr32(part(obj, BASE_Y), 0);
    setw(obj, 0x1DE, 2);
    setw(obj, 4, 0x10);
    setw(obj, TIMER, 0x1C0);
    setw(obj, BASE_X, 0x120);
    setw(obj, BASE_Y, 0x1E0);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    setw(obj, 0x48, obj);
    setw(obj, 0x4A, obj);
    QueueSoundUnless1(0x95);
    ZLeoState10(obj);
}

/* $051E0E. State 4 (never run, in bytes the disassembler did not reach), the base y one less a
 * frame to $E8 (then the flash ends), the floor at the flames' y, the script at $52C56. */
void ZLeoState04(uint16_t obj)
{
    addw(part(obj, BASE_Y), -1);
    if ((int16_t)w(obj, BASE_Y) < 0xE8) {
        setw(obj, BASE_Y, 0xE8);
        wr8(v_flashFlags, 0);
    }
    wr16(FLOOR_Y, (uint16_t)(w(obj, FLAME_Y) + 0));
    ZLeoBody(0x052C56, obj);
}

/* (loc_52046, never run) The death starts, state 6, the button map off, the spawns 8, the
 * flash, the timer stopped, harmless, the player's input script $34, the floor falling (bit 2
 * of its +2, its speed -1), the script from its start, $C0 frames, the roar's chunks, the sound
 * queue's countdown, state 6 run at once. */
void ZLeoDeathStart(uint16_t obj)
{
    setw(obj, 4, 6);
    wr8(v_pauseFlags, 0x40);
    wr16(v_spawnDelay, 8);
    wr8(v_flashFlags, 2);
    set8(v_timerStop, 0);
    wr8(part(obj, 0x21), 0);
    wr16(v_inputScript, 0x34);
    set8(FLOOR + 2, 2);
    wr32(FLOOR_SPEED, 0xFFFF0000);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    setw(obj, TIMER, 0xC0);
    ZLeoRoarChunks();
    wr8(v_soundCountdown, 1);
    ZLeoState06(obj);
}

/* $052096. State 6 (never run), TIMER frames shaking, palette line 1 flashing, debris and the
 * floor's fall, the script at $52C68, then state 8. */
void ZLeoState06(uint16_t obj)
{
    addw(part(obj, TIMER), -1);
    if (!((int16_t)w(obj, TIMER) < 0)) {
        wr16(v_shakeLevelA, 4);
        wr16(v_shakeLevelB, 1);
        FlashLine1();
        ZLeoDebris(obj);
        ZLeoFloorFall(obj);
        ZLeoBody(0x052C68, obj);
        return;
    }
    next_state(obj);
    setw(obj, TIMER, 0);
    ZLeoState08(obj);
}

/* $0520C8. State 8 (never run), every 4 frames the tint one more, to 8, the Valkirie (type
 * $354 at $DB80, at ($120, $F0)), the tiles rebased, the chunks at $52154, a sound, else the
 * tint, debris, the script at $52C68. */
void ZLeoState08(uint16_t obj)
{
    if (!(rd16(v_gameFrames) & 3)) {
        addw(part(obj, TIMER), 1);
        if (w(obj, TIMER) == 8) {
            next_state(obj);
            setw(obj, TIMER, 0);
            wr16(VALKIRIE, 0x354);
            wr16(VALKIRIE + 4, 0);
            wr16(VALKIRIE + 0x10, 0x120);
            wr16(VALKIRIE + 0x14, 0xF0);
            RebaseTiles(0x2080, 0x6000, 3);
            DrawChunks(0x052154);
            QueueSoundUnless2(0x14);
            ZLeoState0A(obj);
            return;
        }
    }
    ZLeoDeathTint(obj);
    ZLeoDebris(obj);
    ZLeoBody(0x052C68, obj);
}

/* $052138. State $A (never run), every 4 frames the tint one more, to $11, unset, $120 frames,
 * every other object cleared, the palette and its copy white, else the tint. */
void ZLeoState0A(uint16_t obj)
{
    if (!(rd16(v_gameFrames) & 3)) {
        addw(part(obj, TIMER), 1);
        if (w(obj, TIMER) == 0x11) {
            next_state(obj);
            setw(obj, 8, 0);
            setw(obj, 0x48, 0x120);
            ClearObjectsBut(0x3F8, 0);
            for (uint16_t a0 = 0xE380; a0 < 0xE400; a0 += 2) {
                wr16((uint16_t)(a0 - 0x80), 0xEEE);
                wr16(a0, 0xEEE);
            }
            ZLeoState0C(obj);
            return;
        }
    }
    ZLeoDeathTint(obj);
}

/* $05218C. State $C (never run), after +$48 frames the fade out, the pause flags $80, the
 * game over 4, the clear time saved. */
void ZLeoState0C(uint16_t obj)
{
    addw(part(obj, 0x48), -1);
    if (!((int16_t)w(obj, 0x48) < 0)) return;
    next_state(obj);
    wr16(v_fadeMode, 0x8002);
    wr16(v_fadeLevel, 0);
    wr16(v_fadeComponents, 0xE000);
    wr8(v_pauseFlags, 0x80);
    wr16(0xA29C, 2);
    wr16(v_gameOver, 4);
    SaveClearTime();
}

/* $051EB6. State $10 (the entrance), at $1B8 frames left a sound, TIMER frames of plane B
 * shaking with the script at $52C7A, then line 3's tint colour, TIMER -$A, TIMER2 0, the job
 * list at $51F50, state $12 run at once. */
void ZLeoState10(uint16_t obj)
{
    /* charged by instruction, paid before each call, ZLeoBody its own (the fit was 108 and 250
     * after the body) */
    uint32_t c = 16;
    if (w(obj, TIMER) == 0x1B8) {
        cpu_charge_insn(c + 8 + 8 + 20);
        QueueSoundUnless2(0xF7);
        c = 0;
    } else c += 10;
    addw(part(obj, TIMER), -1);
    if (!((int16_t)w(obj, TIMER) < 0)) {
        wr16(v_shakeLevelB, 2);
        cpu_charge_insn(c + 16 + 8 + 16 + 8 + 4 + 10);
        ZLeoBody(0x052C7A, obj);
        return;
    }
    next_state(obj);
    setw(obj, TINT3_WHICH, 0xE000);
    setw(obj, TIMER, 0xFFF6);
    setw(obj, TIMER2, 0);
    uint32_t list = 0x051F50;
    cpu_charge_insn(c + 16 + 10 + 16 + 16 + 16 + 16 + 8 + 4 + 20);
    NextJob(&list);
    ZLeoState12(obj);
}

/* $051EFE. State $12, the base y half a pixel less a frame to $F0, once below $144 (TIMER2),
 * every 8 frames TIMER one more to 0, line 3 tinted by it, the planes shake, the script at
 * $52C7A. At $F0, $20 frames, state $14 run at once. */
void ZLeoState12(uint16_t obj)
{
    /* charged by instruction, paid before each call, ZLeoBody its own (the fit was 198 and 254
     * after the body) */
    uint32_t c = 32 + 16;
    addl(part(obj, BASE_Y), (uint32_t)-0x8000);
    if (!((int16_t)w(obj, BASE_Y) < 0xF0)) {
        int frames = 1;
        c += 8 + 12;
        if (w(obj, TIMER2)) c += 10;
        else if (c += 8 + 16, (int16_t)w(obj, BASE_Y) < 0x144) { addw(part(obj, TIMER2), 1); c += 8 + 16; }
        else { c += 10; frames = 0; }
        if (frames) {
            c += 12 + 8;
            if (rd16(v_gameFrames) & 7) c += 10;
            else {
                addw(part(obj, TIMER), 1);
                c += 8 + 16;
                if ((int16_t)w(obj, TIMER) < 0) c += 10;
                else { setw(obj, TIMER, 0); c += 8 + 16; }
            }
        }
        setw(obj, TINT3, w(obj, TIMER));
        wr16(v_shakeLevelA, 3);
        wr16(v_shakeLevelB, 1);
        cpu_charge_insn(c + 20 + 16 + 16 + 8 + 4 + 10);
        ZLeoBody(0x052C7A, obj);
        return;
    }
    cpu_charge_insn(c + 10 + 16 + 16 + 16 + 16 + 16);   /* on into state $14 */
    next_state(obj);
    setw(obj, BASE_Y, 0xF0);
    setw(obj, TIMER, 0x20);
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, 3);
    ZLeoState14(obj);
}

/* $051F76. State $14, TIMER frames of the script at $52C7A, then the script from its start,
 * $20 frames, the shake, the roar's chunks, state $16 run at once. */
void ZLeoState14(uint16_t obj)
{
    /* charged by instruction, paid before each call, ZLeoBody its own (the fit was 64 and 252
     * after the body) */
    addw(part(obj, TIMER), -1);
    if (!((int16_t)w(obj, TIMER) < 0)) {
        cpu_charge_insn(16 + 8 + 8 + 4 + 10);
        ZLeoBody(0x052C7A, obj);
        return;
    }
    cpu_charge_insn(16 + 10 + 16 + 16 + 16 + 16 + 16 + 16 + 18);
    next_state(obj);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    setw(obj, TIMER, 0x20);
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, 3);
    ZLeoRoarChunks();
    ZLeoState16(obj);
}

/* $051FAA. State $16 (the rise), the script at $52C8C, the flames shown at its flag, at its
 * end, from its start, $60 frames, the mouth's chunks, a sound, state $18 run at once. */
void ZLeoState16(uint16_t obj)
{
    /* charged by instruction, paid before each call, ZLeoBody its own (the fit was 90 and 254
     * after the body) */
    if (!((int16_t)w(obj, 0x58) < 0)) {
        int show = bit8(part(obj, SCRIPT_FLAGS), 0);
        clr8(part(obj, SCRIPT_FLAGS), 0);
        uint32_t c = 12 + 8 + 20;
        if (show) {
            cpu_charge_insn(c + 8 + 18);
            ZLeoFlamesShow(obj);
            c = 0;
        } else c += 10;
        cpu_charge_insn(c + 8 + 4 + 10);
        ZLeoBody(0x052C8C, obj);
        return;
    }
    next_state(obj);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    setw(obj, TIMER, 0x60);
    cpu_charge_insn(12 + 10 + 16 + 16 + 16 + 16 + 18);
    ZLeoMouthChunks();
    cpu_charge_insn(8 + 20);
    QueueSoundUnless2(0xEC);
    ZLeoState18(obj);
}

/* $051FE8. State $18, TIMER frames of the script at $52C9C with the floor, then from the
 * start, $40 frames, state $1A run at once. */
void ZLeoState18(uint16_t obj)
{
    /* charged by instruction, paid before each call, ZLeoFloorBody its own (the fit was 92 and
     * 252 after) */
    addw(part(obj, TIMER), -1);
    if (!((int16_t)w(obj, TIMER) < 0)) {
        cpu_charge_insn(16 + 8 + 8 + 4 + 10);
        ZLeoFloorBody(0x052C9C, obj);
        return;
    }
    cpu_charge_insn(16 + 10 + 16 + 16 + 16 + 16);
    next_state(obj);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    setw(obj, TIMER, 0x40);
    ZLeoState1A(obj);
}

/* $05200C. State $1A, TIMER frames of the script at $52CB0 with the floor, then the boss's
 * message, state $1C run at once. */
void ZLeoState1A(uint16_t obj)
{
    /* charged by instruction, paid before each call, ZLeoFloorBody its own (the fit was 92 and
     * 254 after) */
    addw(part(obj, TIMER), -1);
    if (!((int16_t)w(obj, TIMER) < 0)) {
        cpu_charge_insn(16 + 8 + 8 + 4 + 10);
        ZLeoFloorBody(0x052CB0, obj);
        return;
    }
    next_state(obj);
    cpu_charge_insn(16 + 10 + 16 + 4 + 20);
    MessageStart(0);
    ZLeoState1C(obj);
}

/* $052028. State $1C, while the stage timer runs, the script at $52CB0 with the floor, then
 * state $1E, the flash ending, run at once. */
void ZLeoState1C(uint16_t obj)
{
    /* charged by instruction, paid before each call, ZLeoFloorBody its own (the fit was 90 and
     * 256 after) */
    if (rd16(v_stageTimer)) {
        cpu_charge_insn(12 + 10 + 8 + 4 + 10);
        ZLeoFloorBody(0x052CB0, obj);
        return;
    }
    cpu_charge_insn(12 + 8 + 16 + 16 + 10);
    setw(obj, 4, 0x1E);
    wr8(v_flashFlags, 0);
    ZLeoState1E(obj);
}

/* (loc_521C2) State $1E again, the script from its start, not rising, run at once. */
static void rest_again(uint16_t obj)
{
    setw(obj, 4, 0x1E);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    wr8(part(obj, RISING), 0);
    ZLeoState1E(obj);
}

/* (loc_5220A) The attack, state $38, the roar's chunks, $80 frames, an orbiter, the claws'
 * lowering 4, state $38 run at once. */
static void attack_start(uint16_t obj)
{
    /* its move.w and bsr.w the caller's, then by instruction */
    setw(obj, 4, 0x38);
    ZLeoRoarChunks();
    setw(obj, TIMER, 0x80);
    cpu_charge_insn(16 + 18);
    ZLeoSpawnOrbiter(obj);
    setw(obj, 0xB28, 4);
    setw(obj, 0xC48, 4);
    cpu_charge_insn(16 + 16);
    ZLeoState38(obj);
}

/* $0521D6. State $1E (the rest), TIMER frames of the script at $52CB0 with the floor, then the
 * attack, or (never in the recorded play) under health $4200 one time in 4 (in 2 under $2500)
 * the final rise (state $26). */
void ZLeoState1E(uint16_t obj)
{
    /* charged by instruction, paid before each call, ZLeoFloorBody its own (the fit was 96 and
     * 248 after), loc_5220A (the attack's start) to its bsr.w charged here */
    addw(part(obj, TIMER), -1);
    if (!((int16_t)w(obj, TIMER) < 0)) {
        cpu_charge_insn(16 + 10 + 8 + 4 + 10);
        ZLeoFloorBody(0x052CB0, obj);
        return;
    }
    uint32_t c = 16 + 8 + 16;
    if ((int16_t)rd16(v_bossHealth) < 0x4200) {
        uint16_t mask = 3;
        c += 8 + 4 + 16;
        if ((int16_t)rd16(v_bossHealth) < 0x2500) { mask = 1; c += 8 + 4; }
        else c += 10;
        c += 12 + 4;
        if (!(rd16(v_random) & mask)) {
            cpu_charge_insn(c + 10 + 10);
            ZLeoRiseStart(obj);
            return;
        }
        c += 8;
    } else c += 10;
    cpu_charge_insn(c + 10 + 16 + 18);
    attack_start(obj);
}

/* $05222A. State $38, at $60 frames left the mouth's chunks, TIMER frames of the script at
 * $52CB0 with the floor, then an attack at random (its script from the longs at $5225C)
 * state $20 with the script from its start, a sound, run at once. */
void ZLeoState38(uint16_t obj)
{
    /* charged by instruction, paid before each call, ZLeoFloorBody its own (the fit was 122 and
     * 248 after) */
    uint32_t c = 16;
    if (w(obj, TIMER) == 0x60) {
        cpu_charge_insn(c + 8 + 18);
        ZLeoMouthChunks();
        c = 0;
    } else c += 10;
    addw(part(obj, TIMER), -1);
    if (!((int16_t)w(obj, TIMER) < 0)) {
        cpu_charge_insn(c + 16 + 10 + 8 + 4 + 10);
        ZLeoFloorBody(0x052CB0, obj);
        return;
    }
    cpu_charge_insn(c + 16 + 8 + 12 + 8 + 12 + 30 + 10 + 16 + 16 + 16 + 16 + 8 + 20);
    uint16_t which = rd16(v_random) & 0xC;
    setw(obj, PATTERN, which);
    wr32(part(obj, SCRIPT), rom32(0x05225C + which));
    setw(obj, 4, 0x20);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    wr8(part(obj, SCRIPT_FLAGS), 0);
    QueueSoundUnless2(0xD1);   /* charged above */
    ZLeoState20(obj);
}

/* $05228A. State $20, the attack's script with the floor until its flag, then state $22 run at
 * once. */
void ZLeoState20(uint16_t obj)
{
    /* charged by instruction, paid before each call, ZLeoFloorBody its own (the fit was 102 and
     * 250 after) */
    int flag = bit8(part(obj, SCRIPT_FLAGS), 0);
    clr8(part(obj, SCRIPT_FLAGS), 0);
    if (!flag) {
        cpu_charge_insn(20 + 8 + 16 + 10);
        ZLeoFloorBody(rd32(part(obj, SCRIPT)), obj);
        return;
    }
    cpu_charge_insn(20 + 10 + 16);
    next_state(obj);
    ZLeoState22(obj);
}

/* $05229E. State $22 (firing), the shots and the attack's script with the floor until the
 * script ends, then from its start, $10 frames, state $24 run at once. */
void ZLeoState22(uint16_t obj)
{
    /* charged by instruction, paid before each call, ZLeoFloorBody its own (the fit was 38 and
     * 324 after) */
    if (!((int16_t)w(obj, 0x58) < 0)) {
        cpu_charge_insn(12 + 8 + 18);
        ZLeoFire(obj);
        cpu_charge_insn(16 + 10);
        ZLeoFloorBody(rd32(part(obj, SCRIPT)), obj);
        return;
    }
    cpu_charge_insn(12 + 10 + 16 + 16 + 16 + 16);
    next_state(obj);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    setw(obj, TIMER, 0x10);
    ZLeoState24(obj);
}

/* $0522C4. State $24, at TIMER's end a sound for attack 8, the script at $52CC2 with the floor
 * until it ends, then $40 frames of the rest (state $1E, run at once). */
void ZLeoState24(uint16_t obj)
{
    /* charged by instruction, paid before each call, ZLeoFloorBody its own (the fit was 118 and
     * 252 after), loc_521C2 charged here */
    addw(part(obj, TIMER), -1);
    uint32_t c = 16;
    if (w(obj, TIMER)) c += 10;
    else if (c += 8 + 16, w(obj, PATTERN) != 8) c += 10;
    else {
        cpu_charge_insn(c + 8 + 8 + 20);
        QueueSoundUnless2(0x3A);
        c = 0;
    }
    c += 12;
    if ((int16_t)w(obj, 0x58) < 0) {
        setw(obj, TIMER, 0x40);
        cpu_charge_insn(c + 8 + 16 + 10 + 16 + 16 + 16 + 16);
        rest_again(obj);
        return;
    }
    cpu_charge_insn(c + 10 + 8 + 4 + 10);
    ZLeoFloorBody(0x052CC2, obj);
}

/* (loc_522F6, never run) The final rise starts, state $26, the script from its start, the
 * flash's bit 1, harmless, the timer stopped, state $26 run at once. */
void ZLeoRiseStart(uint16_t obj)
{
    setw(obj, 4, 0x26);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    wr8(part(obj, SCRIPT_FLAGS), 0);
    set8(v_flashFlags, 1);
    wr8(part(obj, 0x21), 0);
    set8(v_timerStop, 0);
    ZLeoState26(obj);
}

/* $05231A. State $26 (never run), the script at $52D1C with the floor until its flag, then the
 * stage's bit 2, the floor falling at -$10, sounds, the roar's chunks, line 3 tinted -8,
 * state $28 run at once. */
void ZLeoState26(uint16_t obj)
{
    int flag = bit8(part(obj, SCRIPT_FLAGS), 0);
    clr8(part(obj, SCRIPT_FLAGS), 0);
    if (!flag) {
        ZLeoFloorBody(0x052D1C, obj);
        return;
    }
    next_state(obj);
    set8(STAGE_FLAGS, 2);
    set8(FLOOR + 2, 2);
    wr32(FLOOR_SPEED, 0xFFF00000);
    QueueSoundUnless2(0x4F);
    ZLeoRoarChunks();
    setw(obj, TINT3_WHICH, 0xE000);
    setw(obj, TINT3, 0xFFF8);
    QueueSoundUnless2(0x13);
    ZLeoState28(obj);
}

/* $052368. State $28 (never run), the script at $52D1C until it ends, the player held (input
 * script $34) $20 above the floor while it is under $40, then 3 claws, the script from its
 * start, state $2A run at once. */
void ZLeoState28(uint16_t obj)
{
    if (!((int16_t)w(obj, 0x58) < 0)) {
        if ((int16_t)rd16(FLOOR_Y) < 0x40) {
            wr16(v_inputScript, 0x34);
            wr16(PLAYER_Y, (uint16_t)(rd16(FLOOR_Y) - 0x20));
            wr32(FLOOR_SPEED, 0);
        }
        ZLeoBody(0x052D1C, obj);
        return;
    }
    next_state(obj);
    setw(obj, TIMER, 3);
    setw(obj, 0x58, 0);
    setw(obj, 0xC, 0xFFFF);
    ZLeoState2A(obj);
}

/* $0523AA. State $2A (never run), at the script's flag a claw (the left on odd counts) raised
 * 9 and thrown, TIMER times, the script at $52D44, restarted at its end, then the rise
 * state $2C, rising, $80 frames, run at once. */
void ZLeoState2A(uint16_t obj)
{
    int flag = bit8(part(obj, SCRIPT_FLAGS), 0);
    clr8(part(obj, SCRIPT_FLAGS), 0);
    if (flag) {
        uint16_t a4 = bit8(part(obj, TIMER + 1), 0) ? CLAWS : CLAW2;
        wr16((uint16_t)(a4 + 0x48), 9);
        ZLeoClawThrow(a4, obj);
        addw(part(obj, TIMER), -1);
        if ((int16_t)w(obj, TIMER) < 0) {
            next_state(obj);
            wr8(part(obj, RISING), 1);
            wr32(part(obj, RISE), 0);
            setw(obj, TIMER, 0x80);
            ZLeoState2C(obj);
            return;
        }
    }
    if ((int16_t)w(obj, 0x58) < 0) {
        setw(obj, 0x58, 0);
        setw(obj, 0xC, 0xFFFF);
    }
    ZLeoBody(0x052D44, obj);
}

/* $052400. State $2C (never run), TIMER frames rising faster (by $4000 to $78000), the base y
 * four times the rise more to $180, plane B drawn, the script at $52D44, then $80 frames,
 * state $2E run at once. */
void ZLeoState2C(uint16_t obj)
{
    addw(part(obj, TIMER), -1);
    if (!((int16_t)w(obj, TIMER) < 0)) {
        addl(part(obj, RISE), 0x4000);
        if (!((int32_t)rd32(part(obj, RISE)) < 0x78000)) wr32(part(obj, RISE), 0x78000);
        addl(part(obj, BASE_Y), rd32(part(obj, RISE)) << 2);
        if (!((int16_t)w(obj, BASE_Y) < 0x180)) setw(obj, BASE_Y, 0x180);
        ZLeoPlaneB(obj);
        ZLeoBody(0x052D44, obj);
        return;
    }
    next_state(obj);
    setw(obj, TIMER, 0x80);
    ZLeoState2E(obj);
}

/* (loc_52456) Plane B drawn, the rows, the floor's table (the body not placed). */
static void rise_frame(uint16_t obj)
{
    ZLeoPlaneB(obj);
    ZLeoRows();
    ZLeoHintTable();
}

/* $052450. State $2E (never run), TIMER frames of plane B rising, then the floor at -$40 moving
 * up at 5, the player at ($120, the floor's y - $20), $80 frames, state $30 run at once. */
void ZLeoState2E(uint16_t obj)
{
    addw(part(obj, TIMER), -1);
    if (!((int16_t)w(obj, TIMER) < 0)) {
        rise_frame(obj);
        return;
    }
    next_state(obj);
    wr32(FLOOR_Y, 0xFFC00000);
    wr32(FLOOR_SPEED, 0x50000);
    wr16(PLAYER_X, 0x120);
    wr16(PLAYER_Y, (uint16_t)(rd16(FLOOR_Y) - 0x20));
    setw(obj, TIMER, 0x80);
    ZLeoState30(obj);
}

/* (loc_524F6) The palette's cycle, every $10 frames (with the player free) a pickup, plane B,
 * the rows, the table. */
static void rise_pickups(uint16_t obj)
{
    ZLeoPaletteCycle();
    if (!rd16(v_inputScript) && !(rd16(v_gameFrames) & 0xF)) ZLeoSpawnPickup(obj);
    rise_frame(obj);
}

/* $05248E. State $30 (never run), the player's script released once the floor is past $C0
 * (the stage's bit 2 and the timer stop cleared), the floor's fall slowed by $880 to a stop,
 * else TIMER frames, then the rise slowed by $2000 to -$78000, or state $32 and, with plane B
 * under $240, state $34, else the pickups. */
void ZLeoState30(uint16_t obj)
{
    if (rd16(v_inputScript) && !((int16_t)rd16(FLOOR_Y) < 0xC0)) {
        wr16(v_inputScript, 0);
        clr8(STAGE_FLAGS, 2);
        clr8(v_timerStop, 0);
    }
    int slow = 1;
    if (bit8(FLOOR + 2, 2)) {
        addl(FLOOR_SPEED, (uint32_t)-0x880);
        if ((int32_t)rd32(FLOOR_SPEED) < 0) {
            clr8(FLOOR + 2, 2);
            wr32(FLOOR_SPEED, 0);
        } else {
            slow = 0;
        }
    }
    if (slow) {
        addw(part(obj, TIMER), -1);
        if ((int16_t)w(obj, TIMER) < 0) {
            next_state(obj);
            ZLeoState32(obj);
            return;
        }
    }
    addl(part(obj, RISE), (uint32_t)-0x2000);
    if ((int32_t)rd32(part(obj, RISE)) < (int32_t)0xFFF88000) wr32(part(obj, RISE), 0xFFF88000);
    rise_pickups(obj);
}

/* $0524EE. State $32 (never run), with plane B under $240 state $34 (the base y $F0 of a
 * long $2400000, line 3's colour, the flames' y $200), run at once, else the pickups. */
void ZLeoState32(uint16_t obj)
{
    if ((int16_t)rd16(v_camBY) < 0x240) {
        next_state(obj);
        setw(obj, 0x58, 0);
        setw(obj, 0xC, 0xFFFF);
        wr32(part(obj, BASE_Y), 0x2400000);
        addw(part(obj, BASE_Y), 0xF0);
        setw(obj, TINT3_WHICH, 0xE000);
        setw(obj, TIMER, 0);
        setw(obj, FLAME_Y, 0x200);
        ZLeoState34(obj);
        return;
    }
    rise_pickups(obj);
}

/* $05257E. State $34 (never run), the base y by the rise, plane B drawn, before the landing
 * (TIMER 0) line 3 tinted -$A, the palette cycled on a hit, and once the floor is past the
 * flames' y + 4 a sound, TIMER 1 and the script from its start, the script at $52D58, after it
 * the script at $52D5E with the floor while the base y is $F0 or more, else state $36 (plane
 * B at $100, the base y $F0, $20 frames, the flash's bit 1 cleared, it can be hit), run at
 * once. */
void ZLeoState34(uint16_t obj)
{
    addl(part(obj, BASE_Y), rd32(part(obj, RISE)));
    ZLeoPlaneB(obj);
    if (!w(obj, TIMER)) {
        setw(obj, TINT3, 0xFFF6);
        if (rd16(HIT_FLAG)) ZLeoPaletteCycle();
        if (!((int16_t)(uint16_t)(w(obj, FLAME_Y) + 4 - rd16(FLOOR_Y)) >= 0)) {
            QueueSoundUnless2(0xF0);
            addw(part(obj, TIMER), 1);
            setw(obj, 0x58, 0);
            setw(obj, 0xC, 0xFFFF);
        } else {
            ZLeoBody(0x052D58, obj);
            return;
        }
    }
    if ((int16_t)w(obj, BASE_Y) < 0xF0) {
        next_state(obj);
        wr32(v_camBY, 0x100000);
        wr32(part(obj, BASE_Y), 0xF00000);
        setw(obj, TIMER, 0x20);
        clr8(v_flashFlags, 1);
        wr8(part(obj, 0x21), 0x10);
        ZLeoState36(obj);
        return;
    }
    ZLeoFloorBody(0x052D5E, obj);
}

/* $05260A. State $36 (never run), TIMER frames of the script at $52D5E with the floor, then
 * $80 frames of the rest. */
void ZLeoState36(uint16_t obj)
{
    addw(part(obj, TIMER), -1);
    if (!((int16_t)w(obj, TIMER) < 0)) {
        ZLeoFloorBody(0x052D5E, obj);
        return;
    }
    setw(obj, TIMER, 0x80);
    rest_again(obj);
}

/* (loc_52624) The floor 4 below the flames' y, then the body. */
void ZLeoFloorBody(uint32_t script, uint16_t obj)
{
    cpu_charge_insn(12 + 4 + 12);   /* by instruction */
    wr16(FLOOR_Y, (uint16_t)(w(obj, FLAME_Y) + 4));
    ZLeoBody(script, obj);
}

/* (loc_5262E) The body, the script, the 15 parts placed (the shared code at $343CE), the
 * camera ($120 - x, y - $104 less plane A's shake), the claw's picture, the flames and claws
 * placed, the rows, the floor's table, the eye's colour two frames in four. */
void ZLeoBody(uint32_t script, uint16_t obj)
{
    /* charged by instruction, paid before each call (its callers' fits had it after the calls) */
    cpu_charge_insn(18);
    ZLeoScript(script, obj);
    cpu_charge_insn(4 + 20);
    MetaUpdate(obj, 15);
    wr16(v_camX, (uint16_t)(0x120 - w(obj, 0x10)));
    wr16(v_camY, (uint16_t)(w(obj, 0x14) - 0x104 - rd16(v_shakeA)));
    cpu_charge_insn(76 + 18);
    ZLeoClawPicture(obj);
    cpu_charge_insn(18);
    ZLeoFlames(obj);
    cpu_charge_insn(18);
    ZLeoClaws(obj);
    cpu_charge_insn(18);
    ZLeoRows();
    cpu_charge_insn(18);
    ZLeoHintTable();
    if (!bit8(v_gameFrames + 1, 1)) {
        cpu_charge_insn(16 + 8 + 16 + 16);
        wr16(EYE_COLOUR, 0x8C);
        return;
    }
    cpu_charge_insn(16 + 10 + 16 + 16);
    wr16(EYE_COLOUR, 0x2EE);
}

/* $052682. The floor's rows, with the camera's y + $20 not negative and changed, a row drawn
 * (a chunk list at $9604, the VRAM word from $5271E, $2000, 5 and 0, then 6 bytes of chunks
 * from the lists at $5272A) when it falls below the next bound of $5270E, or cleared when it
 * rises above the last. */
void ZLeoRows(void)
{
    uint16_t d7 = rd16(ROWS);
    int16_t d0 = (int16_t)(rd16(v_camY) + 0x20);
    if (d0 < 0) return;
    int16_t d1 = (int16_t)rd16(ROWS + 2);
    wr16(ROWS + 2, (uint16_t)d0);
    if (d0 == d1) return;
    if (d0 < d1) {
        if (!(d0 < (int16_t)rom16(0x05270E + d7 + 2))) return;
        addw(ROWS, 2);
        wr16(ROW_DESC, rom16(0x05271E + d7));
        wr16(ROW_DESC + 2, 0x2000);
        wr8(ROW_DESC + 4, 5);
        wr8(ROW_DESC + 5, 0);
        uint32_t a1 = rom32(0x05272A + 2 * d7);
        wr32(ROW_DESC + 6, rom32(a1));
        wr16(ROW_DESC + 10, rom16(a1 + 4));
    } else {
        if (d0 < (int16_t)rom16(0x05270E + d7)) return;
        addw(ROWS, -2);
        wr16(ROW_DESC, rom16(0x05271E + d7 - 2));
        wr16(ROW_DESC + 2, 0x2000);
        wr8(ROW_DESC + 4, 5);
        wr8(ROW_DESC + 5, 0);
        wr32(ROW_DESC + 6, 0);
        wr16(ROW_DESC + 10, 0);
    }
    DrawChunks(0xFFFF0000u | ROW_DESC);
}

/* $052766. The flames shown (bit 7 of +$E of the second and third of each column). */
void ZLeoFlamesShow(uint16_t obj)
{
    set8(part(obj, 0x7EE), 7);
    set8(part(obj, 0x90E), 7);
    set8(part(obj, 0xA2E), 7);
    set8(part(obj, 0x84E), 7);
    set8(part(obj, 0x96E), 7);
    set8(part(obj, 0xA8E), 7);
}

/* $05279E. The floor (type $40C at $DB20) at ($150, $120), harmless to shots (+$21 $20), its
 * box $FF000100, its place kept in +$48 and +$4C. */
void ZLeoFloorSpawn(void)
{
    uint16_t a0 = FLOOR;
    wr16(a0, 0x40C);
    wr16((uint16_t)(a0 + 2), 0x400);
    wr16((uint16_t)(a0 + 0x56), 0);
    wr8((uint16_t)(a0 + 0x21), 0x20);
    wr16((uint16_t)(a0 + 0x46), 6);
    wr32((uint16_t)(a0 + 0x28), 0xFF000100);
    wr16((uint16_t)(a0 + 0x10), 0x150);
    wr16((uint16_t)(a0 + 0x14), 0x120);
    wr16((uint16_t)(a0 + 0x48), 0x150);
    wr16((uint16_t)(a0 + 0x4C), 0x120);
}

/* $0527DE. The mouth's chunks (the list at $527EA). */
void ZLeoMouthChunks(void)
{
    DrawChunks(0x0527EA);
}

/* $0527F2. The roar's chunks (the list at $527FE). */
void ZLeoRoarChunks(void)
{
    DrawChunks(0x0527FE);
}

/* $052806. The H-interrupt effect's table at $9E00, plane B's scroll ($8A) from the floor's y
 * less $8B (or $FF out of 1-$DD), the camera's y negated as the line, then $1F (or $FF with the
 * floor at $148 or below), the floor's y + $98 negated, and a last block. */
void ZLeoHintTable(void)
{
    uint16_t a0 = HINT_TABLE;
    uint16_t d7 = (uint16_t)-rd16(v_camY);
    int16_t d0 = (int16_t)(rd16(FLOOR_Y) - 0x8B);
    /* by instruction, 44, the bound's branches, 72, the floor's bmi.s, 168 with the rts (the
     * fit was 334) */
    cpu_charge_insn(44 + (d0 == 0 ? 18 : d0 < 0 ? 26 : d0 < 0xDE ? 34 : 40) + 72
                    + ((int16_t)rd16(FLOOR_Y) < 0x148 ? 10 : 16) + 168);
    if (d0 <= 0 || !(d0 < 0xDE)) d0 = 0xFF;
    wr16(a0, (uint16_t)(d0 | 0x8A00));
    wr16((uint16_t)(a0 + 2), d7);
    wr16((uint16_t)(a0 + 4), 0x8B00);
    wr16((uint16_t)(a0 + 6), 0x8230);
    uint16_t d2 = 0x8A1F;
    if (!((int16_t)rd16(FLOOR_Y) < 0x148)) d2 = 0x8AFF;
    d2_w(d2);
    wr16((uint16_t)(a0 + 8), d2);
    wr16((uint16_t)(a0 + 10), d7);
    wr16((uint16_t)(a0 + 12), 0x8B00);
    wr16((uint16_t)(a0 + 14), 0x8230);
    wr16((uint16_t)(a0 + 16), 0x8AFF);
    wr16((uint16_t)(a0 + 18), (uint16_t)-(uint16_t)(rd16(FLOOR_Y) + 0x98));
    wr16((uint16_t)(a0 + 20), 0x8B02);
    wr16((uint16_t)(a0 + 22), 0x8210);
    wr16((uint16_t)(a0 + 24), 0x8AFF);
    wr16((uint16_t)(a0 + 26), d7);
    wr16((uint16_t)(a0 + 28), 0x8B00);
    wr16((uint16_t)(a0 + 30), 0x8230);
}

/* $05287A. The stage's chunks (the list at $52892), the queue's command $81 patched 3 times. */
void ZLeoChunks(void)
{
    DrawChunks(0x052892);
    PatchQueue(0x81, 3);
}

/* $0528B2. The claw part's ($C860) picture by its angle (the table at $528C8, the shared code
 * at $34874). */
void ZLeoClawPicture(uint16_t obj)
{
    wr16(0xC860 + 0xE, rd16(0xC860 + 0xE) & 0xE7FF);
    PartFrame(0xC860, CLAW_TABLE, obj);
}

/* $0528D8. The three columns of flames placed from the flames' base, the columns 10 apart and
 * leaning by 2 a flame, each flame 12 above the base plus the value at $9434 (whole, half and
 * quarter). */
void ZLeoFlames(uint16_t obj)
{
    /* charged by instruction before each column (the last run into, the fit was 58 and 52) */
    int16_t lean = (int8_t)rd8(ANIM + 0x34);
    d2_w((uint16_t)lean);
    cpu_charge_insn(8 + 12 + 4 + 8 + 4 + 4 + 18);
    ZLeoFlameColumn(FLAMES, (uint16_t)-2, (uint16_t)-10, (uint16_t)lean, obj);
    cpu_charge_insn(8 + 4 + 4 + 18);
    ZLeoFlameColumn(FLAMES + 3 * 0x60, 0, 0, (uint16_t)lean, obj);
    cpu_charge_insn(8 + 4 + 4);
    ZLeoFlameColumn(FLAMES + 6 * 0x60, 2, 10, (uint16_t)lean, obj);
}

/* $0528FE. A column of three flames (a0, three slots apart... the next at +$60), their x from
 * the base's plus dx, each `lean` further, their y 12 above the base's plus the lean, its half
 * and its quarter. */
void ZLeoFlameColumn(uint16_t a0, uint16_t lean, uint16_t dx, uint16_t v, uint16_t obj)
{
    uint16_t x = (uint16_t)(dx + w(obj, FLAME_X));
    wr16((uint16_t)(a0 + 0x10), x);
    x += lean;
    wr16((uint16_t)(a0 + 0x70), x);
    x += lean;
    wr16((uint16_t)(a0 + 0xD0), x);
    uint16_t base = (uint16_t)(w(obj, FLAME_Y) - 12);
    wr16((uint16_t)(a0 + 0xD4), (uint16_t)(v + base));
    wr16((uint16_t)(a0 + 0x74), (uint16_t)(((int16_t)v >> 1) + base));
    wr16((uint16_t)(a0 + 0x14), (uint16_t)(((int16_t)v >> 2) + base));
}

/* $05293C. The two claws placed $22 either side of the body. */
void ZLeoClaws(uint16_t obj)
{
    /* charged by instruction before each claw (the last run into, the fit was 34 and 16) */
    cpu_charge_insn(8 + 8 + 18);
    ZLeoClaw(CLAWS, 0xFFDE, obj);
    cpu_charge_insn(8 + 8);
    ZLeoClaw(CLAW2, 0x22, obj);
}

/* $05294E. A claw of three parts (a0) at dx from the body, its lift (+$48) one less a frame,
 * its parts $29 above the body plus the lift, then $20 less plus half, then $1C less plus half
 * again. */
void ZLeoClaw(uint16_t a0, uint16_t dx, uint16_t obj)
{
    int16_t lift = (int16_t)rd16((uint16_t)(a0 + 0x48));
    if (lift) {
        lift--;
        wr16((uint16_t)(a0 + 0x48), (uint16_t)lift);
    }
    uint16_t x = (uint16_t)(dx + w(obj, 0x10));
    wr16((uint16_t)(a0 + 0x10), x);
    wr16((uint16_t)(a0 + 0x70), x);
    wr16((uint16_t)(a0 + 0xD0), x);
    uint16_t y = (uint16_t)(0xFFD7 + w(obj, 0x14) + lift);
    wr16((uint16_t)(a0 + 0x14), y);
    lift >>= 1;
    d2_w((uint16_t)lift);
    y = (uint16_t)(y - 0x20 + lift);
    wr16((uint16_t)(a0 + 0x74), y);
    y = (uint16_t)(y - 0x1C + lift);
    wr16((uint16_t)(a0 + 0xD4), y);
}

/* $052990. (never run) The death's tint, the planes shake, palette line 0 tinted twice TIMER
 * (to 14), line 1's 31 colours by TIMER. */
void ZLeoDeathTint(uint16_t obj)
{
    wr16(v_shakeLevelA, 6);
    wr16(v_shakeLevelB, 2);
    int16_t level = (int16_t)(w(obj, TIMER) * 2);
    if (!(level < 0xE)) level = 14;
    TintColours((uint16_t)level, 15, 0xE000, LINE0);
    TintColours(w(obj, TIMER), 30, 0xE000, 0xE342);
}

/* $0529CE. (never run) The death's debris, a sound, in a free slot one time in 8 a piece
 * (FallingPiece174), else a spark moving by four times a random word, one of two pictures, placed at
 * random within $40 and $20 of the body. */
void ZLeoDebris(uint16_t obj)
{
    DebrisSound();
    uint16_t a0, type;
    if (!FreeSlot28Down(&a0, &type)) return;
    if (!(rd16(v_random) & 7)) {
        FallingPiece174(a0);
    } else {
        Spark160(a0);
        wr32((uint16_t)(a0 + 0x18), (uint32_t)((int32_t)(int16_t)rd16(v_random) << 2));
        wr32((uint16_t)(a0 + 8), 0x0E953C);
        wr16((uint16_t)(a0 + 0x1C), 0xFFFE);
        if (bit8(v_random, 0)) {
            wr32((uint16_t)(a0 + 8), 0x0E9560);
            wr16((uint16_t)(a0 + 0x1C), 0);
        }
    }
    wr8((uint16_t)(a0 + 0x20), 0);
    wr16((uint16_t)(a0 + 0x10), (uint16_t)((rd8(v_random) & 0x7F) - 0x40 + w(obj, 0x10)));
    wr16((uint16_t)(a0 + 0x14), (uint16_t)((rd8(0xFF09) & 0x7F) - 0x20 + w(obj, 0x14)));
}

/* $052A54. (never run) The floor's fall while the effect runs, faster by $800, at $200 stopped
 * there, the boss's y speed 0 and the effect off. */
void ZLeoFloorFall(uint16_t obj)
{
    if (!rd16(v_hintEffect)) return;
    if ((int16_t)rd16(FLOOR_Y) < 0x200) {
        addl(FLOOR_SPEED, 0x800);
        return;
    }
    wr32(part(obj, 0x1C), 0);
    wr16(FLOOR_Y, 0x200);
    wr16(v_hintEffect, 0);
    wr16(v_hintState, 0);
}

/* (loc_348AA, in the shared code's sub_34874 routine, ZLeoFrame jumps there) For each of the
 * entries at a2 (a value's high byte, then its delta), the way from the value to the frame's
 * byte at a0, each taken from the base byte at a1 (in a byte), times $100 over d3 frames (the
 * dividend left as it was when the quotient does not fit a word), into the delta. */
static void frame_deltas(uint32_t a0, uint32_t a1, uint16_t a2, int16_t d3, int d7)
{
    for (int i = 0; i <= d7; i++) {
        uint8_t base = rom8(a1 + (uint32_t)i);
        uint16_t d0 = (uint16_t)((rom8(a0 + (uint32_t)i) - base) & 0xFF);
        uint16_t d1 = (uint16_t)((((int16_t)rd16(a2) >> 8) - base) & 0xFF);
        int32_t dividend = (int16_t)(d0 - d1) * 256;
        int32_t q = d3 ? dividend / d3 : dividend;   /* (a zero would be a trap on the 68k) */
        uint16_t result = (q < -32768 || q > 32767) ? (uint16_t)dividend : (uint16_t)q;
        wr16((uint16_t)(a2 + 2), result);
        a2 += 4;
    }
}

/* a value at $9400 as the 68k's long, the word in the high word, shifted right by 7 */
static uint32_t anim_long(uint16_t at)
{
    return (uint32_t)((int32_t)((uint32_t)rd16(at) << 16) >> 7);
}

/* the long after swap / and.w #$1FE / swap, its high word in $1FE, its low word kept */
static uint32_t masked(uint32_t v) { return (v & 0x01FE0000u) | (v & 0xFFFFu); }
static uint16_t angle_of(uint32_t v) { return (uint16_t)(v >> 16) & 0x1FE; }

/* $052A80. A script step (as Wolf Garopa's, with 14 values and the frames from $52D68), the
 * flags cleared, with the frame over the next entries from +$58 ($80 and a byte the flags,
 * $FFFE the end, $FFFF a loop, else a word and a frame's offset), else the frame counted down
 * and the deltas added. Then the parts' angles, the first two from their values (twice each
 * byte), the limbs' as sums of the values down each limb in the 68k's longs (the fractions
 * carrying), the lower parts' repeated, the body at the base plus the values at $942C and
 * $9430, plane B a quarter of them (not in y while rising). */
void ZLeoScript(uint32_t a1, uint16_t obj)
{
    wr8(part(obj, SCRIPT_FLAGS), 0);
    /* charged by instruction (the 68000's times, as GaropaScript's), paid before each call */
    uint32_t c = 16 + 12;
    if ((int16_t)w(obj, 0xC) < 0) {
        c += 8;
        for (;;) {
            int16_t d0 = (int16_t)w(obj, 0x58);
            c += 12;
            if (d0 < 0) { cpu_charge_insn(c + 10); goto angles; }
            c += 12 + 18;
            uint32_t at = a1 + (uint32_t)(int32_t)d0;
            if (rom8(at) == 0x80) {
                wr8(part(obj, SCRIPT_FLAGS), rom8(at + 1));
                addw(part(obj, 0x58), 2);
                c += 8 + 22 + 16 + 10;
                continue;
            }
            uint16_t d3 = rom16(at);
            c += 10 + 14 + 8;
            if (d3 == 0xFFFE) {
                setw(obj, 0x58, d3);
                cpu_charge_insn(c + 8 + 12 + 16);
                return;
            }
            c += 10 + 8;
            if (d3 == 0xFFFF) {
                setw(obj, 0x58, 0);
                setw(obj, SCRIPT_STEPS, 0);
                c += 8 + 16 + 16 + 10;
                continue;
            }
            wr16(v_scratch, d3);
            cpu_charge_insn(c + 10 + 12 + 8 + 14 + 4 + 16 + 4 + 18);
            ZLeoFrame(FRAMES + (uint32_t)(int32_t)(int16_t)rom16(at + 2), d3 & 0xFF, obj);
            setw(obj, 0xC, rd8(v_scratch));
            addw(part(obj, 0x58), 4);
            addw(part(obj, SCRIPT_STEPS), 1);
            c = 4 + 12 + 12 + 16 + 16 + 12;
            if ((int16_t)w(obj, 0xC) < 0) { cpu_charge_insn(c + 10); goto angles; }
            c += 8;
            break;
        }
    } else {
        c += 10;
    }
    addw(part(obj, 0xC), -1);
    cpu_charge_insn(c + 16 + 8 + 4 + 20);
    AnglesStep(ANIM, 13);
angles:;
    setw(obj, 0xB6, (uint16_t)((rd8(ANIM) << 1) & 0x1FE));
    setw(obj, 0x116, (uint16_t)((rd8(ANIM + 4) << 1) & 0x1FE));
    uint32_t d2 = anim_long(ANIM + 8);
    setw(obj, 0x176, angle_of(d2));
    d2 = masked(d2);
    uint32_t d1 = anim_long(ANIM + 0xC) + d2;
    setw(obj, 0x1D6, angle_of(d1));
    d1 = masked(d1);
    d2 = anim_long(ANIM + 0x10) + d1;
    setw(obj, 0x236, angle_of(d2));
    d2 = masked(d2);
    d1 = anim_long(ANIM + 0x14) + d2;
    setw(obj, 0x296, angle_of(d1));
    d2 = anim_long(ANIM + 0x18);
    setw(obj, 0x2F6, angle_of(d2));
    setw(obj, 0x356, angle_of(d2));
    d2 = masked(d2);
    d1 = anim_long(ANIM + 0x1C) + d2;
    setw(obj, 0x3B6, angle_of(d1));
    setw(obj, 0x416, angle_of(d1));
    d1 = masked(d1);
    d2 = anim_long(ANIM + 0x20) + d1;
    setw(obj, 0x476, angle_of(d2));
    setw(obj, 0x4D6, angle_of(d2));
    d2 = masked(d2);
    d1 = anim_long(ANIM + 0x24) + d2;
    setw(obj, 0x536, angle_of(d1));
    setw(obj, 0x596, angle_of(d1));
    d1 = masked(d1);
    d2 = anim_long(ANIM + 0x28) + d1;
    setw(obj, 0x5F6, angle_of(d2));
    reg_d2 = (d2 << 16) | angle_of(d2);   /* swap, and.w #$1FE */
    int16_t v = (int8_t)rd8(ANIM + 0x2C);
    setw(obj, 0x10, (uint16_t)(v + w(obj, BASE_X)));
    wr16(v_camBX, (uint16_t)((v >> 2) + 0x20));
    v = (int8_t)rd8(ANIM + 0x30);
    setw(obj, 0x14, (uint16_t)(v + w(obj, BASE_Y)));
    /* the angles, the setup 20, the first two 32 and 36, the limbs' nine longs 690, x 74, y 56,
     * then rts or plane B's y */
    cpu_charge_insn(20 + 32 + 36 + 690 + 74 + 56 + (rd8(part(obj, RISING)) ? 10 + 16 : 8 + 10 + 8 + 4 + 12 + 16));
    if (rd8(part(obj, RISING))) return;
    wr16(v_camBY, (uint16_t)(0x20 - (v >> 2)));
}

/* $052C34. A frame of a script loaded, +$C its length, the deltas of the 14 values at $9400
 * toward the frame's bytes at a0 (the base bytes at $52D68). */
void ZLeoFrame(uint32_t a0, uint16_t length, uint16_t obj)
{
    setw(obj, 0xC, length);
    frame_deltas(a0, FRAMES, ANIM, (int16_t)length, 13);
}

/* $052EE4. (never run) Plane B risen by the rise (its row from its y less 8 above, less $E8
 * below, in the planes' coding), the row drawn (DrawRow at x 0, the screen at $52F22). */
void ZLeoPlaneB(uint16_t obj)
{
    int32_t rise = (int32_t)rd32(part(obj, RISE));
    addl(v_camBY, (uint32_t)rise);
    uint16_t d1;
    if (rise >= 0) {
        d1 = (uint16_t)(rd16(v_camBY) - 8);
        if (!((int16_t)d1 < 0)) d1 += 0xE001;
    } else {
        d1 = (uint16_t)(rd16(v_camBY) - 0xE8);
        if ((int16_t)d1 < (int16_t)0xE001) d1 -= 0xE000;
    }
    DrawRow(0, d1, 0x052F22);
}

/* $052F32. The shots, every 4 frames the planes shake, line 3 tinted 3 steps in a random
 * colour, a flash (the effect at $2ADC8) in a free slot and a shot (type $468) in another with a
 * sound, moving $28 along the firing part's angle from its position (offset by the words at
 * $5303A and $5303C by eighths, the flash jittered by -8..7), its picture by the angle. */
void ZLeoFire(uint16_t obj)
{
    if (rd16(v_gameFrames) & 3) return;
    wr16(v_shakeLevelA, 4);
    wr16(v_shakeLevelB, 1);
    uint16_t a0, type;
    if (!FreeSlot28Down(&a0, &type)) return;
    setw(obj, TINT3_WHICH, 0xC000);
    if (!bit8(v_random, 0)) setw(obj, TINT3_WHICH, 0x8000);
    setw(obj, TINT3, 3);
    SpawnEffect(a0, 0x02ADC8);
    wr8((uint16_t)(a0 + 0x20), 4);
    wr16((uint16_t)(a0 + 2), 0x8040);
    uint16_t a3 = a0;
    if (!FreeSlot28Down(&a0, &type)) return;
    QueueSoundUnless2(0x36);
    wr16(a0, 0x468);
    wr16((uint16_t)(a0 + 2), 0x8C80);
    wr8((uint16_t)(a0 + 0x21), 0x42);
    wr32((uint16_t)(a0 + 0x2C), 0xFE02FE02);
    wr16((uint16_t)(a0 + 0x26), 0xA);
    wr8((uint16_t)(a0 + 0x20), 8);
    uint16_t angle = w(obj, FIRE_ANGLE);
    d2_w(angle);
    wr32((uint16_t)(a0 + 0x1C), (uint32_t)((int32_t)sine((int16_t)(angle - 0x80)) * 0x28));
    wr32((uint16_t)(a0 + 0x18), (uint32_t)((int32_t)sine((int16_t)angle) * 0x28));
    uint16_t i = (uint16_t)(((int16_t)(angle + 0x20) >> 4) & 0x1C);
    uint16_t y = (uint16_t)(rom16(0x05303A + i) + w(obj, FIRE_Y)), x = (uint16_t)(rom16(0x05303C + i) + w(obj, FIRE_X));
    wr16((uint16_t)(a0 + 0x14), y);
    wr16((uint16_t)(a0 + 0x10), x);
    y += (uint16_t)((rd8(v_random) & 0xF) - 8);
    x += (uint16_t)((rd8(0xFF09) & 0xF) - 8);
    wr16((uint16_t)(a3 + 0x14), y);
    wr16((uint16_t)(a3 + 0x10), x);
    wr16((uint16_t)(a0 + 0xE), 0xC489);
    wr16((uint16_t)(a0 + 8), 0xA00);
    wr16((uint16_t)(a0 + 0xA), 0xF4F4);
}

/* $05305A. Type $468, a shot, once the spawns stop, hit (bit 7 of +$22) it bounces back as a
 * spark unless struck (bit 4), when it is deleted three times in four or becomes a health
 * pickup, out of x $80-$1BF or above y $70 deleted, below the floor's y, moving down, a sound
 * and it bounces up, its attributes blink. */
void ZLeoShot(uint16_t obj)
{
    if ((int16_t)rd16(v_spawnDelay) < 0 && bit8(part(obj, 0x22), 7)) {
        if (!bit8(part(obj, 0x22), 4)) {
            wr32(part(obj, 0x18), (uint32_t)-rd32(part(obj, 0x18)));
            wr32(part(obj, 0x1C), (uint32_t)-rd32(part(obj, 0x1C)));
            wr32(part(obj, 8), 0x0E95DC);
            Spark160Self(obj);
            return;
        }
    } else if ((int16_t)rd16(v_spawnDelay) < 0) {
        if (!((int16_t)w(obj, 0x10) >= 0x1C0) && !((int16_t)w(obj, 0x10) < 0x80) && (int16_t)w(obj, 0x14) >= 0x70) {
            if ((int16_t)(rd16(FLOOR_Y) - w(obj, 0x14)) < 0 && !((int16_t)w(obj, 0x1C) < 0)) {
                QueueSoundUnless2(0x37);
                wr32(part(obj, 0x1C), (uint32_t)-rd32(part(obj, 0x1C)));
            }
            setw(obj, 0xE, bit8(v_gameFrames + 1, 0) ? 0xC489 : 0xE489);
            return;
        }
        set8(part(obj, 2), 4);
        return;
    }
    if (rd16(v_random) & 3) {
        set8(part(obj, 2), 4);
        return;
    }
    DropHealthHere(obj);
}

/* $0530EE. An orbiter (type $46C) in a free slot at the body, turning either way at random,
 * the three tints set (8, $C and $E steps of $8000), a sound. */
void ZLeoSpawnOrbiter(uint16_t obj)
{
    uint16_t way = rd16(v_random) & 0x100;
    uint16_t a0, type;
    if (!FreeSlot28Down(&a0, &type)) return;
    setw(obj, TINT0, 8);
    setw(obj, TINT0_WHICH, 0x8000);
    setw(obj, TINT1, 0xC);
    setw(obj, TINT1_WHICH, 0x8000);
    setw(obj, TINT3, 0xE);
    setw(obj, TINT3_WHICH, 0x8000);
    QueueSoundUnless2(0xCB);
    wr16(a0, 0x46C);
    wr16((uint16_t)(a0 + 2), 0x8000);
    wr16((uint16_t)(a0 + 8), 0xF00);
    wr16((uint16_t)(a0 + 0xA), 0xF0F0);
    wr8((uint16_t)(a0 + 0x20), 4);
    wr16((uint16_t)(a0 + 0x10), w(obj, 0x10));
    wr16((uint16_t)(a0 + 0x14), w(obj, 0x14));
    wr16((uint16_t)(a0 + 0x14), (uint16_t)(rd16((uint16_t)(a0 + 0x14)) + 0));
    wr8((uint16_t)(a0 + 0x21), 0x40);
    wr32((uint16_t)(a0 + 0x2C), 0xFA06FA06);
    wr16((uint16_t)(a0 + 0x26), 0xF3);
    wr16((uint16_t)(a0 + 0x48), 0x10);
    wr16((uint16_t)(a0 + 0x50), 4);
    wr16((uint16_t)(a0 + 0x56), way);
}

/* (loc_532BA) A spark (Spark88, the picture $E953C) in a free slot within 8 of the object,
 * in front of it, moving against it. */
static void shard_spark(uint16_t obj)
{
    uint16_t a0, type;
    if (!FreeSlot28Down(&a0, &type)) return;
    wr32((uint16_t)(a0 + 8), 0x0E953C);
    Spark88(a0);
    wr16((uint16_t)(a0 + 0x10), (uint16_t)((rd8(v_random) & 0xF) - 8 + w(obj, 0x10)));
    wr16((uint16_t)(a0 + 0x14), (uint16_t)((rd8(0xFF09) & 0xF) - 8 + w(obj, 0x14)));
    wr8((uint16_t)(a0 + 0x20), (uint8_t)(rd8(part(obj, 0x20)) + 4));
    wr32((uint16_t)(a0 + 0x18), (uint32_t)-rd32(part(obj, 0x18)));
    wr32((uint16_t)(a0 + 0x1C), (uint32_t)-rd32(part(obj, 0x1C)));
}

/* $053182. Type $46C, an orbiter, out of y $80-$17F deleted, once the spawns stop, hit (bit 7
 * of +$22) it becomes a spark (shaking plane A) unless struck (bit 4), when it becomes a
 * shard (type $498, loc_53242, never run), else its angle 6 and radius 5 more a frame, its
 * speed from the angle a quarter on, its place round the boss ($C630), its attributes by the
 * frame (the words at $5323A), every other frame its sparks. */
void ZLeoOrbiter(uint16_t obj)
{
    if (!((int16_t)w(obj, 0x14) < 0x180) || (int16_t)w(obj, 0x14) < 0x80) {
        set8(part(obj, 2), 4);
        return;
    }
    if ((int16_t)rd16(v_spawnDelay) < 0) {
        int hit = bit8(part(obj, 0x22), 7);
        clr8(part(obj, 0x22), 7);
        if (!hit) {
            addw(part(obj, 0x56), 6);
            addw(part(obj, 0x50), 5);
            uint16_t a = w(obj, 0x56) & 0x1FE;
            int16_t s1 = sine((int16_t)(a - 0x80)), s2 = sine((int16_t)a);
            uint16_t b = (uint16_t)((a + 0x80) & 0x1FE);
            wr32(part(obj, 0x1C), (uint32_t)((int32_t)sine((int16_t)(b - 0x80)) << 5));
            wr32(part(obj, 0x18), (uint32_t)((int32_t)sine((int16_t)b) << 4));
            int16_t r = (int16_t)w(obj, 0x50);
            uint32_t y = (uint32_t)((int32_t)s1 * r) + rd32(BOSS + 0x14), x = (uint32_t)((int32_t)s2 * r) + rd32(BOSS + 0x10);
            reg_d2 = x;
            wr32(part(obj, 0x14), y);
            wr32(part(obj, 0x10), x);
            setw(obj, 0xE, rom16(0x05323A + ((rd16(v_gameFrames) << 1) & 6)));
            if (bit8(v_gameFrames + 1, 0)) shard_spark(obj);
            return;
        }
        int struck = bit8(part(obj, 0x22), 4);
        clr8(part(obj, 0x22), 4);
        if (struck) {
            QueueSoundUnless2(0x7C);
            wr16(obj, 0x498);
            setw(obj, 2, 0x8E00);
            wr8(part(obj, 0x21), 1);
            wr8(part(obj, 0x22), 0);
            wr8(part(obj, 0x23), 0);
            setw(obj, 0x26, 0x154);
            wr32(part(obj, 0x1C), 0);
            wr32(part(obj, 0x18), 0x100000);
            if (!bit8(PLAYER_ATTR, 3)) wr32(part(obj, 0x18), (uint32_t)-rd32(part(obj, 0x18)));
            ZLeoShard(obj);
            return;
        }
    }
    wr16(v_shakeLevelA, 3);
    wr32(part(obj, 8), 0x0E953C);
    Spark160Self(obj);
}

/* $053282. Type $498, a shard (never run), hit (bit 7 of +$22) a sound, plane A shakes, it
 * stops and becomes a spark, else every 4 frames a spark. */
void ZLeoShard(uint16_t obj)
{
    int hit = bit8(part(obj, 0x22), 7);
    clr8(part(obj, 0x22), 7);
    if (hit) {
        QueueSoundUnless2(0xBC);
        wr16(v_shakeLevelA, 3);
        wr32(part(obj, 0x18), 0);
        wr32(part(obj, 0x1C), 0);
        wr32(part(obj, 8), 0x0E9850);
        Spark160Self(obj);
        return;
    }
    if (rd16(v_gameFrames) & 3) return;
    shard_spark(obj);
}

/* $053318. (never run) A claw thrown, a piece (type $188) $40 above the claw a4, rising at
 * $1.8, for 2 frames, a claw object (type $470) $68 above, rising at $10, for $10 frames, line
 * 3 tinted 7 steps, a sound. */
void ZLeoClawThrow(uint16_t a4, uint16_t obj)
{
    uint16_t a0, type;
    if (!FreeSlot28Down(&a0, &type)) return;
    wr16(a0, 0x188);
    wr16((uint16_t)(a0 + 2), 0xC480);
    wr16((uint16_t)(a0 + 0xE), 0xC380);
    wr32((uint16_t)(a0 + 8), 0x0ED382);
    wr8((uint16_t)(a0 + 0x20), 0);
    wr32((uint16_t)(a0 + 0x1C), 0xFFFE8000);
    wr16((uint16_t)(a0 + 0x10), rd16((uint16_t)(a4 + 0x10)));
    wr16((uint16_t)(a0 + 0x14), (uint16_t)(rd16((uint16_t)(a4 + 0x14)) - 0x40));
    wr16((uint16_t)(a0 + 0x48), 2);
    if (!FreeSlot28Down(&a0, &type)) return;
    wr16(a0, 0x470);
    wr16((uint16_t)(a0 + 2), 0xC480);
    wr16((uint16_t)(a0 + 0xE), 0xC380);
    wr32((uint16_t)(a0 + 8), 0x0ED47E);
    wr8((uint16_t)(a0 + 0x20), 0x60);
    wr32((uint16_t)(a0 + 0x1C), 0xFFF00000);
    wr16((uint16_t)(a0 + 0x10), rd16((uint16_t)(a4 + 0x10)));
    wr16((uint16_t)(a0 + 0x14), (uint16_t)(rd16((uint16_t)(a4 + 0x14)) - 0x68));
    wr16((uint16_t)(a0 + 0x48), 0x10);
    setw(obj, TINT3_WHICH, 0x4000);
    setw(obj, TINT3, 7);
    QueueSoundUnless2(0xEA);
}

/* $0533BE. Type $470, a thrown claw (never run), +$48 frames rising faster by 8, then
 * deleted. */
void ZLeoThrownClaw(uint16_t obj)
{
    addw(part(obj, 0x48), -1);
    if ((int16_t)w(obj, 0x48) < 0) {
        set8(part(obj, 2), 4);
        return;
    }
    addl(part(obj, 0x1C), (uint32_t)-0x80000);
}

/* $0533D6. (never run) A pickup's fall, lines 0 and 1 tinted 3 steps of $6000, a sound, a
 * carrier (type $478) in a free slot at y $4E0 and a pickup (type $424, Pickup424Look) in another at
 * y $14C, both at a random x within $38 of the player's, the carrier drifts at a random
 * eighth, toward x $120 at 6. */
void ZLeoSpawnPickup(uint16_t obj)
{
    uint16_t a0, type;
    if (!FreeSlot28Down(&a0, &type)) return;
    setw(obj, TINT0_WHICH, 0x6000);
    setw(obj, TINT0, 3);
    setw(obj, TINT1_WHICH, 0x6000);
    setw(obj, TINT1, 3);
    QueueSoundUnless2(0x59);
    wr16(a0, 0x478);
    wr16((uint16_t)(a0 + 2), 0xC080);
    wr16((uint16_t)(a0 + 0xE), 0x6380);
    wr32((uint16_t)(a0 + 8), 0x0ED47E);
    wr8((uint16_t)(a0 + 0x20), 8);
    wr8((uint16_t)(a0 + 0x21), 0);
    wr16((uint16_t)(a0 + 0x26), 0xC8);
    wr8((uint16_t)(a0 + 0x21), 0x40);
    wr32((uint16_t)(a0 + 0x2C), 0x9070F808);
    wr16((uint16_t)(a0 + 0x14), 0x4E0);
    uint16_t a3 = a0;
    if (!FreeSlot28Down(&a0, &type)) return;
    wr16(a0, 0x424);
    wr16((uint16_t)(a0 + 2), 0x8080);
    wr8((uint16_t)(a0 + 0x20), 4);
    Pickup424Look(a0);
    wr16((uint16_t)(a0 + 0x48), 0x20);
    wr32((uint16_t)(a3 + 0x56), (uint32_t)(int32_t)(int16_t)(rd16(v_random) & 0xE000));
    wr16((uint16_t)(a0 + 0x14), 0x14C);
    uint16_t x = (uint16_t)((rd16(v_random) & 0x70) - 0x38 + rd16(PLAYER_X));
    wr16((uint16_t)(a0 + 0x10), x);
    wr16((uint16_t)(a3 + 0x10), x);
    if ((int16_t)x < 0x120) {
        wr32((uint16_t)(a3 + 0x18), 0x60000);
        return;
    }
    wr32((uint16_t)(a3 + 0x18), 0xFFFA0000);
}

/* $0534AC. Type $478, a pickup's carrier (never run), the hit flag set, x by its drift (+$56),
 * in state 0 it rises $20 a frame to y $F0, then $10 frames (state 2), then it rises until
 * off the top, deleted. */
void ZLeoCarrier(uint16_t obj)
{
    wr16(HIT_FLAG, 1);
    addl(part(obj, 0x10), rd32(part(obj, 0x56)));
    uint16_t state = w(obj, 4);
    if (!state) {
        addw(part(obj, 0x14), -0x20);
        if ((int16_t)w(obj, 0x14) >= 0xF0) return;
        setw(obj, 0x14, 0xF0);
        next_state(obj);
        setw(obj, 0x4A, 0x10);
        return;
    }
    if (state != 4) {
        addw(part(obj, 0x4A), -1);
        if (!((int16_t)w(obj, 0x4A) < 0)) return;
        next_state(obj);
    }
    addw(part(obj, 0x14), -0x20);
    if (!((int16_t)w(obj, 0x14) < 0)) return;
    set8(part(obj, 2), 4);
}

/* $052512. (never run) The palette's colours $E364, $E37C and $E37E cycled by the frame (the
 * words at $52530, 8 bytes apart). */
void ZLeoPaletteCycle(void)
{
    uint16_t i = (uint16_t)((rd16(v_gameFrames) << 3) & 0x18);
    wr16(0xE364, rom16(0x052530 + i));
    wr16(0xE37C, rom16(0x052532 + i));
    wr16(0xE37E, rom16(0x052534 + i));
}
