/* Viblack, its chain, a head (type $2EC) and ten links (type $2F0). The head's +$48 holds its
 * links' slots (words), each link keeps the last four places, y's and sprites of the one before it
 * at +$48, +$50 and +$58 (four words each), the oldest last. */
#include "game.h"

#define CHAIN_LINKS 10
#define CHAIN_FALL  0x02ABF0u        /* the script sub_2A614 gives a piece falling away */
#define CHAIN_TILES 0x04469Eu        /* the sprites' attribute words, by the angle's eighth */
#define CHAIN_TURNS 0x044624u        /* the head's two target angles */

/* loc_444F6, sound $BB, falling at 4.25 a frame, the falling script */
static void chain_fall(uint16_t obj)
{
    QueueSoundUnless2(0xBB);
    wr32(obj + 0x1C, 0x42000);
    SpawnEffectSelf(obj, CHAIN_FALL);
}

/* $0444C2. The head. While v_spawnDelay runs, or once its health (+$24) is spent, it stops, its
 * links come apart (state 4, each after +6 frames, 2, 4, ... 20) and it falls. Below y $200 it is
 * freed with its links (state 2). Else it moves at its angle (+6, a multiple of 8) and passes its
 * place down the links, +$44 counts down, then the angle turns 8 a frame toward +$40, which
 * swaps between $10 and $F0 (+$42) when reached. Hurt (+$44 negative), it goes slower and red. */
void ChainHead(uint16_t obj)
{
    if ((int16_t)rd16(v_spawnDelay) >= 0 || (int16_t)rd16(obj + 0x24) < 0) {
        uint16_t delay = 2;
        for (int i = 0; i < CHAIN_LINKS; i++) {
            uint16_t link = rd16(obj + 0x48 + 2 * i);
            wr8(link + 0x21, 0);
            wr16(link + 6, delay);
            wr16(link + 4, 4);
            delay += 2;
        }
        wr32(obj + 0x18, 0);
        wr32(obj + 0x1C, 0);
        chain_fall(obj);
        return;
    }
    if ((int16_t)(rd16(obj + 0x14) - 0x200) >= 0) {
        set8(obj + 2, 4);
        for (int i = 0; i < CHAIN_LINKS; i++) wr16(rd16(obj + 0x48 + 2 * i) + 4, 2);
        return;
    }

    wr16(obj + 6, rd16(obj + 6) & 0x1F8);
    uint16_t x = (uint16_t)(rd16(v_camX) + rd16(obj + 0x10));
    uint16_t y = rd16(obj + 0x14);
    uint16_t tile = (uint16_t)(((int16_t)(rd16(obj + 6) + 0x20) >> 5) & 0xE);
    uint16_t hurt = 0;
    if ((int16_t)rd16(obj + 0x44) < 0) {
        hurt = 0x8000;
        wr8(obj + 0x20, 0x10);
        wr8(obj + 0x21, 0xC0);
    }
    wr16(obj + 0xE, rom16(CHAIN_TILES + tile));
    wr16(obj + 0xE, rd16(obj + 0xE) | hurt);
    tile |= hurt;
    for (int i = 0; i < CHAIN_LINKS; i++) {
        uint16_t link = rd16(obj + 0x48 + 2 * i);
        for (int k = 0; k < 4; k++) {
            uint16_t old;
            old = rd16(link + 0x48 + 2 * k); wr16(link + 0x48 + 2 * k, x); x = old;
            old = rd16(link + 0x50 + 2 * k); wr16(link + 0x50 + 2 * k, y); y = old;
            old = rd16(link + 0x58 + 2 * k); wr16(link + 0x58 + 2 * k, tile); tile = old;
        }
    }

    uint16_t angle = rd16(obj + 6);
    reg_d2 = (reg_d2 & 0xFFFF0000u) | angle;
    int16_t speed = (int16_t)rd16(obj + 0x44) < 0 ? 15 : 20;
    int16_t sy = (int16_t)rom16(BOSS_SINES - 0x80 + (int16_t)angle);
    int32_t sx = (int16_t)rom16(BOSS_SINES + (int16_t)angle);
    wr32(obj + 0x1C, (uint32_t)(sy * speed));
    wr32(obj + 0x18, (uint32_t)sx << 3);

    wr16(obj + 0x44, rd16(obj + 0x44) - 1);
    if ((int16_t)rd16(obj + 0x44) >= 0) return;
    uint16_t d = (uint16_t)(rd16(obj + 0x40) - rd16(obj + 6));
    reg_d2 = (reg_d2 & 0xFFFF0000u) | d;
    if ((int16_t)d == 0) {
        wr16(obj + 0x42, rd16(obj + 0x42) ^ 2);
        wr16(obj + 0x40, rom16(CHAIN_TURNS + rd16(obj + 0x42)));
        return;
    }
    if ((int16_t)d > 0 ? (int16_t)(d - 0x100) < 0 : (int16_t)(d - 0xFF00) < 0)
        wr16(obj + 6, rd16(obj + 6) + 8);
    else
        wr16(obj + 6, rd16(obj + 6) - 8);
}

/* $044628. A link. State 0, drawn at the oldest place its record holds (+$4E, +$56), the sprite
 * +$5E (bit 15, hurt, red and harmful), what the shots took from its $7000 health (+$24) goes
 * to the head's (+6). State 4, +6 frames, then it falls. Any other state, freed. */
void ChainLink(uint16_t obj)
{
    if (rd16(obj + 4)) {
        if (rd16(obj + 4) != 4) { set8(obj + 2, 4); return; }
        wr16(obj + 6, rd16(obj + 6) - 1);
        if ((int16_t)rd16(obj + 6) < 0) chain_fall(obj);
        return;
    }
    uint16_t head = rd16(obj + 6);
    wr16(obj + 0x10, (uint16_t)(rd16(obj + 0x4E) - rd16(v_camX)));
    wr16(obj + 0x14, rd16(obj + 0x56));
    uint16_t tile = rd16(obj + 0x5E);
    uint16_t hurt = 0;
    if (tile & 0x8000) {
        tile &= 0x7FFF;
        wr8(obj + 0x20, 0x10);
        hurt = 0x8000;
        wr8(obj + 0x21, 0xC0);
    }
    wr16(obj + 0xE, rom16(CHAIN_TILES + tile));
    wr16(obj + 0xE, rd16(obj + 0xE) | hurt);
    uint16_t taken = (uint16_t)(0x7000 - rd16(obj + 0x24));
    wr16(head + 0x24, (uint16_t)(rd16(head + 0x24) - taken));
    wr16(obj + 0x24, 0x7000);
}

/* ---- the boss (type $2B8) ---- */

#define VIBLACK_STATES  0x0439DCu   /* the state table, offsets from $439FC */
#define VIBLACK_FLASH   0x043B0Au   /* the colours its flash and its hits tint */
#define VIBLACK_CHUNKS  0x043AE0u   /* its chunks' list (rebased to $8000) and their drawing */
#define VIBLACK_DRAW    0x043AF0u
#define VIBLACK_COLOURS 0x00C464u   /* its colours, and the stage's back */
#define STAGE_COLOURS   0x00C484u
#define ATTACK_ANGLES   0x043D52u   /* the attack's angles by the frame, sixteen bytes */
#define COLUMN_STEPS    0x0440B0u   /* the columns' slopes by +$4E, eight 16.16 longs */
#define LIFT            0xC680u     /* the lift the player rides (type $10) */
#define CHAIN_SLOT1     0xC6E0u     /* the chains' heads' slots */
#define CHAIN_SLOT2     0xC740u
#define CHAIN_LIST      0xA100u     /* the chain's eleven slots while it is made */
#define HEIGHTS         0x9400u     /* 20 words, the columns' heights, from +$10 under the camera, */
#define HEIGHTS_B       0x9480u     /*   the same for plane B, +$10..+$17 and the last two slanting */
#define ROW_SCROLL      0xEC24u     /* the tilt's rows, ten words down from here and ten up from +4 */
#define ROW_SCROLL_B    0xEC28u
#define PLAYER_VY       (PLAYER_OBJ + 0x1Cu)

/* $044354. Sound $CD every 4 frames. */
void ViblackHum(void)
{
    if (rd16(v_gameFrames) & 3) return;
    QueueSoundUnless2(0xCD);
}

/* $044368. In the first $2F of every $100 frames, every $10, a diving fly (SpawnFlyDiver) at
 * map x $6F0, or $810 while bit 8 of the frame count is clear. */
void ViblackDivers(void)
{
    uint16_t t = rd16(v_gameFrames) & 0xFF;
    if ((int16_t)(t - 0x2F) >= 0) return;
    if (t & 0xF) return;
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    uint16_t x = 0x6F0;
    if (!bit8(v_gameFrames, 0)) x = 0x810;
    SpawnFlyDiver(slot, (uint16_t)(x - rd16(v_camX)));
}

/* $044484. A chain's part (a0), state 0, the sprite words $A00 and $F4F4, bucket $7C, at the
 * boss, not to be hit, its boxes. */
void ViblackChainPart(uint16_t slot, uint16_t obj)
{
    wr16(slot + 4, 0);
    wr16(slot + 8, 0xA00);
    wr16(slot + 0xA, 0xF4F4);
    wr8(slot + 0x20, 0x7C);
    wr16(slot + 0x10, rd16(obj + 0x10));
    wr16(slot + 0x14, rd16(obj + 0x14));
    wr8(slot + 0x21, 0);
    wr32(slot + 0x2C, 0xFF01FF01);
    wr32(slot + 0x28, 0xF808F808);
    wr16(slot + 0x26, 0x4E);
}

/* $0443A4. From y $CE down, a chain in whichever of the two slots is free (none, nothing)
 * sound $CE, ten more slots taken (type $10, hidden) and listed at $A100, the head (type $2EC,
 * its health $2E, +$40 $80, +$44 $10, +$42 0 or 2 at random, its angle $140 to $1BE), its
 * links' slots at +$48, the links (type $2F0, the head at +6, their four places the boss's on
 * the map, their health $7000). */
void ViblackChainSpawn(uint16_t obj)
{
    if ((int16_t)(rd16(obj + 0x14) - 0xCE) < 0) return;
    uint16_t head = CHAIN_SLOT1;
    if (rd16(head)) {
        head = CHAIN_SLOT2;
        if (rd16(head)) return;
    }
    QueueSoundUnless2(0xCE);
    uint16_t list = CHAIN_LIST;
    wr16(list, head);
    list += 2;
    for (int k = 0; k < 10; k++) {
        uint16_t slot, type;
        if (!FreeOrSpareSlot(&slot, &type)) return;
        wr16(slot, 0x10);
        set8(slot + 2, 4);
        wr16(list, slot);
        list += 2;
    }
    list = CHAIN_LIST;
    head = rd16(list);
    list += 2;
    wr16(head, 0x2EC);
    wr16(head + 2, 0x8D00);
    wr16(head + 0x24, 0x2E);
    wr16(head + 0x40, 0x80);
    wr16(head + 0x44, 0x10);
    wr16(head + 0x42, rd8(v_random) & 2);
    wr16(head + 6, (uint16_t)((rd16(v_random) & 0x7E) + 0x140));
    ViblackChainPart(head, obj);
    uint16_t links = (uint16_t)(head + 0x48);
    uint16_t x = rd16(v_camX) + rd16(obj + 0x10), y = rd16(obj + 0x14);
    for (int k = 0; k < 10; k++) {
        uint16_t link = rd16(list);
        list += 2;
        wr16(link, 0x2F0);
        wr16(link + 2, 0x8000);
        wr16(links, link);
        links += 2;
        wr16(link + 6, head);
        wr16(link + 0x48, x); wr16(link + 0x4A, x); wr16(link + 0x4C, x); wr16(link + 0x4E, x);
        wr16(link + 0x50, y); wr16(link + 0x52, y); wr16(link + 0x54, y); wr16(link + 0x56, y);
        ViblackChainPart(link, obj);
        wr16(link + 0x24, 0x7000);
    }
}

/* $0442C2. Toward the goal (+$52 on the map, +$54), the speed (+$50, up by 2 to 6) along the
 * angle to it, within 2 of it both ways, stopped there, 0, else 1. */
uint16_t ViblackSteer(uint16_t obj)
{
    uint16_t dx = rd16(obj + 0x52) - rd16(obj + 0x5E);
    uint32_t d1 = (uint16_t)(rd16(obj + 0x54) - rd16(obj + 0x14)), a0;
    uint16_t a = (uint16_t)(((int16_t)Atan2(dx, &d1, &a0) >> 7) & 0x1FE);
    int16_t speed = (int16_t)rd16(obj + 0x50);
    if (speed < 0 || (int16_t)(speed - 6) < 0) {
        speed += 2;
        wr16(obj + 0x50, (uint16_t)speed);
    }
    wr32(obj + 0x1C, (uint32_t)((int16_t)rom16(BOSS_SINES - 0x80 + a) * speed));
    wr32(obj + 0x18, (uint32_t)((int16_t)rom16(BOSS_SINES + a) * speed));
    int16_t d2 = (int16_t)(rd16(obj + 0x5E) - rd16(obj + 0x52));
    if (d2 < 0) d2 = (int16_t)-d2;
    uint16_t result = 1;
    if (d2 == 2 || (int16_t)(d2 - 2) < 0) {
        d2 = (int16_t)(rd16(obj + 0x14) - rd16(obj + 0x54));
        if (d2 < 0) d2 = (int16_t)-d2;
        if (d2 == 2 || (int16_t)(d2 - 2) < 0) {
            wr32(obj + 0x18, 0);
            wr32(obj + 0x1C, 0);
            wr16(obj + 0x10, rd16(obj + 0x52) - rd16(v_camX));
            wr16(obj + 0x14, rd16(obj + 0x54));
            result = 0;
        }
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)d2;
    return result;
}

/* $04427C. Every other frame a puff (the effect $2AE2E, 9 frames) at x $A0..$19F, y
 * $A0..$DF at random. */
void ViblackPuff(void)
{
    if (bit8(v_gameFrames + 1, 0)) return;
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot + 0x10, (uint16_t)((rd8(v_random) & 0xFF) + 0xA0));
    wr16(slot + 0x14, (uint16_t)((rd8(v_random + 1) & 0x3F) + 0xA0));
    wr16(slot + 0x1C, 9);
    SpawnEffect(slot, 0x2AE2E);
}

/* $0441EC. Every other frame a piece falling from the boss (-8..7 both ways), one in eight a
 * FallingPiece174 object, else a spark (Spark88, $E953C rising 3, or with bit 0 of the random word
 * $E96FC still) thrown 8 times the random word, its bucket $C or $14. */
void ViblackDebrisFall(uint16_t obj)
{
    if (bit8(v_gameFrames + 1, 0)) return;
    uint16_t slot, type;
    if (!FreeSlot28Down(&slot, &type)) return;
    if (!(rd16(v_random) & 7)) {
        FallingPiece174(slot);
    } else {
        Spark88(slot);
        wr32(slot + 0x18, (uint32_t)((int32_t)(int16_t)rd16(v_random) << 3));
        wr32(slot + 8, 0xE953C);
        wr16(slot + 0x1C, 0xFFFD);
        if (bit8(v_random, 0)) {
            wr32(slot + 8, 0xE96FC);
            wr16(slot + 0x1C, 0);
        }
    }
    wr8(slot + 0x20, (uint8_t)((rd8(v_random + 2) & 8) + 0xC));
    wr16(slot + 0x10, (uint16_t)((rd8(v_random) & 0xF) - 8 + rd16(obj + 0x10)));
    wr16(slot + 0x14, (uint16_t)((rd8(v_random + 1) & 7) - 8 + rd16(obj + 0x14)));
}

/* $04418E. A spark (Spark88) about the boss (x -$80..$7F, y -8..7), the mapping $E96FC, or
 * three times in four $E95C0, falling -3 or -2. */
void ViblackDebris(uint16_t obj)
{
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot + 0x14, (uint16_t)((rd8(v_random) & 0xF) - 8 + rd16(obj + 0x14)));
    wr16(slot + 0x10, (uint16_t)((rd8(v_random + 1) & 0xFF) - 0x80 + rd16(obj + 0x10)));
    wr32(slot + 8, 0xE96FC);
    if (rd16(v_random) & 3) wr32(slot + 8, 0xE95C0);
    wr16(slot + 0x1C, (uint16_t)((rd16(v_random) & 1) - 3));
    Spark88(slot);
}

/* (loc_44128) Every other frame a spark (Spark88) under the boss (x -$10..$F, y 8..$17), the
 * mapping $E95DC, or three times in four $E953C, rising 5 to 8. */
static void ViblackSparks(uint16_t obj)
{
    if (bit8(v_gameFrames + 1, 0)) return;
    uint16_t slot, type;
    if (!FreeSlot28(&slot, &type)) return;
    wr16(slot + 0x14, (uint16_t)((rd8(v_random) & 0xF) + 8 + rd16(obj + 0x14)));
    wr16(slot + 0x10, (uint16_t)((rd8(v_random + 1) & 0x1F) - 0x10 + rd16(obj + 0x10)));
    wr32(slot + 8, 0xE95DC);
    if (rd16(v_random) & 3) wr32(slot + 8, 0xE953C);
    Spark88(slot);
    wr16(slot + 0x1C, (uint16_t)((rd16(v_gameFrames) & 3) + 5));
}

/* $043FEA. Plane B's columns, the heights at $9480 to the scroll columns at $8A00, then
 * cleared, plane B's camera at ($120 - x, $168 + y), the eight columns from +$10 down and
 * +$18 up slope away from -y by the step at $440B0 (by +$4E), the two at +$10 and +$16
 * toward -y, the heights at $9400 copied to $9480 from the column the camera's x (and $F)
 * names, as many as fit. d1 as the 68k leaves it. */
uint16_t ViblackColumns(uint16_t obj)
{
    for (int k = 0; k < 10; k++) wr32(v_vscrollColumns + 4 * k, rd32(HEIGHTS_B + 4 * k));
    for (int k = 0; k < 20; k++) wr16(HEIGHTS_B + 2 * k, 0);
    wr16(v_camBX, (uint16_t)(0x120 - rd16(obj + 0x10)));
    uint16_t d0 = (uint16_t)(0x168 + rd16(obj + 0x14));
    wr16(v_camBY, d0);
    uint32_t step = rom32(COLUMN_STEPS + ((rd16(obj + 0x4E) << 2) & 0x1C));
    uint32_t acc = (uint32_t)(uint16_t)-d0 << 16;       /* d0 swapped, its word high, 0 low */
    uint16_t a0 = HEIGHTS + 0x10, a1 = HEIGHTS + 0x18;
    for (int k = 0; k < 8; k++) {
        acc += step;
        a0 -= 2;
        wr16(a0, (uint16_t)(acc >> 16));
        wr16(a1, (uint16_t)(acc >> 16));
        a1 += 2;
    }
    a0 = HEIGHTS + 0x10;
    a1 = HEIGHTS + 0x18;
    acc = (uint32_t)(uint16_t)-rd16(v_camBY) << 16;
    for (int k = 0; k < 2; k++) {
        acc -= step;
        wr16(a0, (uint16_t)(acc >> 16));
        a0 += 2;
        a1 -= 2;
        wr16(a1, (uint16_t)(acc >> 16));
    }
    a0 = HEIGHTS;
    a1 = HEIGHTS_B;
    int16_t d7 = 19;
    d0 = (uint16_t)(rd16(v_camBX) + 0xF);
    int16_t d1 = (int16_t)((int16_t)d0 >> 4);
    /* charged by instruction (the 68000's times), 1,386 to here, the copy 22 a word (26 the
     * last), its setup 54 or 62, 40 or 38 with none, the rts */
    uint32_t c = 1386 + (d1 >= 0 ? 10 + 4 : 8 + 4);
    int16_t n = d1 >= 0 ? (int16_t)(d7 - d1) : (int16_t)(d7 + d1);
    if (n < 0) cpu_charge_insn(c + 10 + 16);
    else cpu_charge_insn(c + (d1 >= 0 ? 8 + 4 + 12 + 8 + 8 : 8 + 4 + 12 + 8 + 8 + 10) + 22 * (uint32_t)n + 26 + 16);
    if (d1 >= 0) {
        d7 = (int16_t)(d7 - d1);
        if (d7 < 0) return (uint16_t)d1;
        d1 = (int16_t)(((int16_t)d0 >> 3) & 0xFFFE);
        a0 = (uint16_t)(a0 + d1);
    } else {
        d7 = (int16_t)(d7 + d1);
        if (d7 < 0) return (uint16_t)d1;
        d1 = (int16_t)(((int16_t)d0 >> 3) & 0xFFFE);
        a1 = (uint16_t)(a1 - d1);
    }
    for (; d7 >= 0; d7--) {
        wr16(a1, rd16(a0));
        a0 += 2;
        a1 += 2;
    }
    return (uint16_t)d1;
}

/* (loc_440D0) The lift at the boss's x and, while the player's x is on the heights ($80 to
 * $1BF), on the height under the player, $168 up. */
static void ViblackLiftPlace(uint16_t obj)
{
    /* charged by instruction (the 68000's times), 66, 82 or 144 */
    wr16(LIFT + 0x10, rd16(obj + 0x10));
    uint16_t d0 = (uint16_t)(rd16(PLAYER_OBJ + 0x10) - 0x80);
    if ((int16_t)d0 < 0) { cpu_charge_insn(66); return; }
    if ((int16_t)(d0 - 0x140) >= 0) { cpu_charge_insn(82); return; }
    cpu_charge_insn(144);
    d0 = (uint16_t)(((int16_t)d0 >> 3) & 0xFFFE);
    wr16(LIFT + 0x14, (uint16_t)(-rd16(HEIGHTS_B + d0) - 0x168));
}

/* $043FE4. The columns, then the lift. d1 as the columns leave it. */
uint16_t ViblackScene(uint16_t obj)
{
    cpu_charge_insn(18);
    uint16_t d1 = ViblackColumns(obj);
    cpu_charge_insn(10);
    ViblackLiftPlace(obj);
    return d1;
}

/* $043FD8. The scene, then the hit flash on its colours. */
void ViblackSceneFlash(uint16_t obj)
{
    ViblackScene(obj);
    FlashList(VIBLACK_FLASH);
}

/* $043FD4. Debris, then the scene and the flash. */
void ViblackSceneDebris(uint16_t obj)
{
    ViblackDebris(obj);
    ViblackSceneFlash(obj);
}

/* $043FC4. The scene, the flash and the sparks under the boss. */
void ViblackSceneSparks(uint16_t obj)
{
    ViblackScene(obj);
    FlashList(VIBLACK_FLASH);
    ViblackSparks(obj);
}

/* $043FBC. The hum and a puff, then the scene, the flash and the sparks. */
void ViblackSceneFx(uint16_t obj)
{
    ViblackHum();
    ViblackPuff();
    ViblackSceneSparks(obj);
}

/* $043EB4. The tilt (+$52, by d1), the boss's y half of it and $C7, the ten rows' scroll
 * words from $EC24 down and $EC28 up, -$10 times the tilt over 24, 27, ... 51, less the
 * camera's y. */
void ViblackTiltRows(uint16_t tilt, uint16_t obj)
{
    wr16(obj + 0x14, (uint16_t)(((int16_t)tilt >> 1) + 0xC7));
    uint16_t d0 = (uint16_t)-rd16(v_camY);
    int16_t d1 = 24;
    int16_t d2 = (int16_t)((uint16_t)-rd16(obj + 0x52) << 4);
    uint16_t a0 = ROW_SCROLL, a1 = ROW_SCROLL_B;
    for (int k = 0; k < 10; k++) {
        uint16_t d3 = (uint16_t)((int32_t)d2 / d1);
        d3 += d0;
        wr16(a0, d3);
        wr16(a1, d3);
        a0 -= 4;
        a1 += 4;
        d1 += 3;
    }
    reg_d2 = (reg_d2 & 0xFFFF0000u) | (uint16_t)d2;
}

/* (loc_43E58 and loc_43E78) The tilt (+$52) toward the swing's end (+$54, kept to -$10..$10)
 * by 4, there, the swing turned round and shortened by 2, then the rows. */
static void ViblackTiltStep(uint16_t obj, int16_t end, int16_t tilt)
{
    if (end < 0) {
        if ((int16_t)(end - (int16_t)0xFFF0) < 0) end = -16;
        if (end != tilt && (int16_t)(end - tilt) < 0) {
            wr16(obj + 0x52, rd16(obj + 0x52) - 4);
            ViblackTiltRows((uint16_t)(tilt - 4), obj);
            return;
        }
        wr16(obj + 0x54, (uint16_t)(-(int16_t)rd16(obj + 0x54) - 2));
    } else {
        if ((int16_t)(end - 0x10) >= 0) end = 16;
        if (end != tilt && (int16_t)(end - tilt) >= 0) {
            wr16(obj + 0x52, rd16(obj + 0x52) + 4);
            ViblackTiltRows((uint16_t)(tilt + 4), obj);
            return;
        }
        wr16(obj + 0x54, (uint16_t)(-(int16_t)rd16(obj + 0x54) + 2));
    }
    ViblackTiltRows(rd16(obj + 0x52), obj);
}

/* (loc_44100) The next goal, the speed 2, map x $740..$7BF and y $E0..$FF at random. */
static void ViblackNewGoal(uint16_t obj)
{
    wr16(obj + 0x50, 2);
    wr16(obj + 0x52, (uint16_t)((rd8(v_random) & 0x7F) + 0x740));
    wr16(obj + 0x54, (uint16_t)((rd8(v_random + 1) & 0x1F) + 0xE0));
}

/* $0439FC. State 0, the HUD's strip $C2F8 at $20, the VDP's register mirror $F7E7 4, the
 * scroll modes 8 and $20, the palette's timer 1, $30 frames, the flash flags 6. */
void ViblackSetup(uint16_t obj)
{
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(v_hudStrip, 0xC2F8);
    wr16(v_hudStripX, 0x20);
    wr8(0xF7E7, 4);
    wr8(v_scrollModeA, 8);
    wr8(v_scrollModeB, 0x20);
    wr16(v_paletteTimer, 1);
    wr16(obj + 0x48, 0x30);
    wr8(v_flashFlags, 6);
    ViblackStart(obj);
}

/* $043A30. State 2, after +$48 frames, the boss's words (its health $5000, its box and kind),
 * at the player's x and y $7C, rising 8, the lift (type $10, kind $20, +$46 4, its box), its
 * colours, the flash reset, its chunks rebased to $8000 and their tiles at $5520 to $2000 (74),
 * drawn, the columns. */
void ViblackStart(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) >= 0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 2, 0xD00);
    wr16(v_bossHealth, 0x5000);
    wr16(v_bossHealthMax, 0x5000);
    wr16(obj + 0x24, 0x1C);
    wr8(obj + 0x21, 0x10);
    wr8(obj + 0x23, 0x80);
    wr32(obj + 0x28, 0xF010F010);
    wr16(obj + 0x10, rd16(PLAYER_OBJ + 0x10));
    wr16(obj + 0x14, 0x7C);
    wr16(obj + 0x1C, 8);
    wr16(LIFT, 0x10);
    wr16(LIFT + 2, 0);
    wr8(LIFT + 0x21, 0x20);
    wr16(LIFT + 0x46, 4);
    wr32(LIFT + 0x28, 0xFF770088);
    uint32_t copy;
    LoadColours(VIBLACK_COLOURS, &copy);
    FlashReset();
    RebaseChunks(VIBLACK_CHUNKS, 0x8000);
    RebaseTiles(0x5520, 0x2000, 73);
    DrawChunks(VIBLACK_DRAW);
    ViblackColumns(obj);
}

/* (loc_43BD0) The player's y on the lift ($20 below it). */
static void ViblackPlayerOnLift(void)
{
    wr16(PLAYER_OBJ + 0x14, (uint16_t)(rd16(LIFT + 0x14) + 0x20));
}

/* $043B28. State 4, the hum, the scene, rising $2000 a frame more until the player is within
 * $20 above, then falling 3, the player's script $30 (bit 5 of the action, bit 4 of the
 * player's attributes), the shots cleared, their priority $8000, plane A shaken by 4, sound
 * $DA, the player on the lift. */
void ViblackDescend(uint16_t obj)
{
    ViblackHum();
    ViblackScene(obj);
    wr32(obj + 0x1C, rd32(obj + 0x1C) - 0x2000);
    uint16_t dy = rd16(PLAYER_OBJ + 0x14) - rd16(obj + 0x14);
    if ((int16_t)(dy - 0x20) >= 0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr32(obj + 0x1C, 0x30000);
    wr16(v_inputScript, 0x30);
    set8(v_playerAction + 1, 5);
    set8(PLAYER_OBJ + 0xE, 4);
    ClearShots16();
    wr16(v_shotPriority, 0x8000);
    wr16(v_shakeLevelA, 4);
    QueueSoundUnless2(0xDA);
    ViblackPlayerOnLift();
}

/* $043B84. State 6, the hum, the scene, the fall slowing $2800 a frame to under -6, then the
 * stage's step on by 2, +$5A $C, the speed -1, the goal ($780, $C8), the flash off, the
 * player's script over (bit 5 clear) and its state on by 2. The player on the lift. */
void ViblackLand(uint16_t obj)
{
    ViblackHum();
    ViblackScene(obj);
    wr32(obj + 0x1C, rd32(obj + 0x1C) - 0x2800);
    if ((int32_t)rd32(obj + 0x1C) < 0 && (int16_t)(rd16(obj + 0x1C) - 0xFFFA) < 0) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        wr16(v_stageStep, rd16(v_stageStep) + 2);
        wr16(obj + 0x5A, 0xC);
        wr16(obj + 0x50, 0xFFFF);
        wr16(obj + 0x52, 0x780);
        wr16(obj + 0x54, 0xC8);
        wr8(v_flashFlags, 0);
        wr16(v_inputScript, 0);
        clr8(v_playerAction + 1, 5);
        wr16(PLAYER_OBJ + 4, rd16(PLAYER_OBJ + 4) + 2);
    }
    ViblackPlayerOnLift();
}

/* $043BE2. State 8, the scene, the divers, the steering to the goal, there, +$5A counting
 * down, run out, the attack (state $10) from ($780, $C8) after 8 to $17 goals, else the next
 * state and a chain, $60 frames (or 8 or $48 while the second slot is taken). */
void ViblackHover(uint16_t obj)
{
    ViblackScene(obj);
    ViblackDivers();
    if (ViblackSteer(obj)) return;
    uint16_t r = rd16(v_random);
    wr16(obj + 0x5A, rd16(obj + 0x5A) - 1);
    if ((int16_t)rd16(obj + 0x5A) < 0) {
        wr16(obj + 4, 0x10);
        wr16(obj + 0x5A, (uint16_t)((r & 0xF) + 8));
        wr16(obj + 0x50, 2);
        wr16(obj + 0x52, 0x780);
        wr16(obj + 0x54, 0xC8);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    ViblackChainSpawn(obj);
    if (!rd16(CHAIN_SLOT2)) {
        wr16(obj + 0x48, 0x60);
        return;
    }
    wr16(obj + 0x48, (uint16_t)((rd16(v_random) & 0x40) + 8));
}

/* $043C46. State $A, the scene, the divers, +$48 frames, then state 8 and a new goal. */
void ViblackChainWait(uint16_t obj)
{
    ViblackScene(obj);
    ViblackDivers();
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) >= 0) return;
    wr16(obj + 4, 8);
    ViblackNewGoal(obj);
}

/* $043C60. State $10, the scene, the steering, there, $100 frames of attack. */
void ViblackAttackGo(uint16_t obj)
{
    ViblackScene(obj);
    if (ViblackSteer(obj)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x48, 0x100);
}

/* $043C76. State $12, the scene, +$48 frames (then state 8 and a new goal), from $20 on,
 * every other frame two shots $1C either side of the boss at the angle at $43D52 (by the
 * frame, mirrored for the right one), aimed shots (speed 36, attribute $8008, dx the slot's
 * type word, dy d1 as the scene or the first shot left it) under $A0 frames, else the effect
 * $2AD4A thrown 8 along it, each on the plane B height under it, $160 up, or hidden off the
 * heights. */
void ViblackAttack(uint16_t obj)
{
    uint16_t d1 = ViblackScene(obj);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) < 0) {
        wr16(obj + 4, 8);
        ViblackNewGoal(obj);
        return;
    }
    if ((int16_t)(rd16(obj + 0x48) - 0x20) < 0) return;
    if (bit8(v_gameFrames + 1, 0)) return;
    uint16_t d6 = (uint16_t)(rom8(ATTACK_ANGLES + (rd16(obj + 0x48) & 0xF)) << 1);
    for (int side = 1; side >= 0; side--) {
        uint16_t slot, type;
        if (!FreeSlot28(&slot, &type)) return;
        if ((int16_t)(rd16(obj + 0x48) - 0xA0) < 0) {
            AimedShot(slot, obj, type, d1, 0x8008, d6, 36);
        } else {
            SpawnEffect(slot, 0x2AD4A);
            wr32(slot + 0x1C, (uint32_t)((int32_t)(int16_t)rom16(BOSS_SINES - 0x80 + d6) << 3));
            wr32(slot + 0x18, (uint32_t)((int32_t)(int16_t)rom16(BOSS_SINES + d6) << 3));
        }
        uint16_t d0 = rd16(obj + 0x10);
        if (side) {
            d0 -= 0x1C;
            d1 = d6;
            d6 = (uint16_t)(0x100 - d1);
        } else {
            d0 += 0x1C;
            set8(slot + 0xE, 3);
        }
        wr16(slot + 0x10, d0);
        d0 -= 0x80;
        if ((int16_t)d0 < 0 || (int16_t)(d0 - 0x140) >= 0) {
            set8(slot + 2, 4);
            continue;
        }
        d0 = (uint16_t)(((int16_t)d0 >> 3) & 0xFFFE);
        wr16(slot + 0x14, (uint16_t)(-rd16(HEIGHTS_B + d0) - 0x160));
    }
}

/* (loc_43D62, in Viblack) The defeat, the sound countdown 1, state $C, the timer stopped,
 * the flash, not to be hit, the spawn delay $80, the goal ($780, $C8). */
void ViblackDefeatStart(uint16_t obj)
{
    wr8(v_soundCountdown, 1);
    wr16(obj + 4, 0xC);
    set8(v_timerStop, 0);
    wr8(v_flashFlags, 2);
    wr8(obj + 0x21, 0);
    wr16(v_spawnDelay, 0x80);
    wr16(obj + 0x52, 0x780);
    wr16(obj + 0x54, 0xC8);
    ViblackDefeatSteer(obj);
}

/* $043D90. State $C, the scene with the flash and sparks, the steering, there, the stage's
 * step on by 2, $80 frames. */
void ViblackDefeatSteer(uint16_t obj)
{
    ViblackSceneSparks(obj);
    if (ViblackSteer(obj)) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(v_stageStep, rd16(v_stageStep) + 2);
    wr16(obj + 0x48, 0x80);
}

/* $043DAA. State $E, the scene with its effects for +$48 frames, then state $14, the HUD's
 * strip at 0. */
void ViblackDefeatWait(uint16_t obj)
{
    ViblackSceneFx(obj);
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) >= 0) return;
    wr16(obj + 4, 0x14);
    wr16(v_hudStripX, 0);
}

/* $043DC0. State $14, the scene with its effects, falling $3000 a frame more to y $100, then
 * the stage's step on by 2. */
void ViblackDefeatRise(uint16_t obj)
{
    ViblackSceneFx(obj);
    wr32(obj + 0x1C, rd32(obj + 0x1C) + 0x3000);
    if ((int16_t)(rd16(obj + 0x14) - 0x100) < 0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(v_stageStep, rd16(v_stageStep) + 2);
}

/* $043DDE. State $16, the scene with its effects, rising $3000 a frame more to above y $C8,
 * then still, the tilt 0 swinging to -$10, the player off the lift (bit 4 of its attributes
 * its state $4C, rising 8, the shots cleared), the lift an object of type $320 (state 0, +$46
 * 2, +$5C 0), the scroll mode 2, sound $4D. */
void ViblackDefeatFall(uint16_t obj)
{
    ViblackSceneFx(obj);
    wr32(obj + 0x1C, rd32(obj + 0x1C) - 0x3000);
    if ((int16_t)(rd16(obj + 0x14) - 0xC8) >= 0) return;
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr32(obj + 0x1C, 0);
    wr16(obj + 0x52, 0);
    wr16(obj + 0x54, 0xFFF0);
    if (bit8(PLAYER_OBJ + 0xE, 4)) {
        wr16(PLAYER_OBJ + 4, 0x4C);
        wr16(PLAYER_VY, 0xFFF8);
        ClearShots16();
    }
    wr16(LIFT, 0x320);
    wr16(LIFT + 2, 0);
    wr16(LIFT + 0x46, 2);
    wr32(LIFT + 0x5C, 0);
    wr8(v_scrollModeA, 2);
    QueueSoundUnless2(0x4D);
}

/* $043E44. State $18, +$4E 0, debris, the scene and the flash, the tilt's swing (+$54), while
 * it lasts, the tilt toward its end, over, the tilt back to 0 by 4, at 0, $140 frames. */
void ViblackTilt(uint16_t obj)
{
    wr16(obj + 0x4E, 0);
    ViblackSceneDebris(obj);
    int16_t tilt = (int16_t)rd16(obj + 0x52), end = (int16_t)rd16(obj + 0x54);
    if (end) {
        ViblackTiltStep(obj, end, tilt);
        return;
    }
    if (tilt < 0) {
        wr16(obj + 0x52, 0);
        ViblackTiltRows(0, obj);
        return;
    }
    wr16(obj + 4, rd16(obj + 4) + 2);
    wr16(obj + 0x48, 0x140);
}

/* $043EF0. State $1A, +$48 frames (then bit 1 of the fade flags clear and the transition at
 * $114D0 from the slot $C6E0), at $100 the boss's approach, the stage's step back by 2 and the
 * swing -$10, at $80 the swing -$18, +$4E 0 but from $E0 to $FF and from $40 to $7F, debris,
 * the scene and the flash, the tilt toward the swing's end while it lasts. */
void ViblackSink(uint16_t obj)
{
    wr16(obj + 0x48, rd16(obj + 0x48) - 1);
    if ((int16_t)rd16(obj + 0x48) < 0) {
        wr16(obj + 4, rd16(obj + 4) + 2);
        clr8(v_fadeFlags, 1);
        BeginTransitionAt(CHAIN_SLOT1, 0x114D0);
    }
    uint16_t d0 = rd16(obj + 0x48);
    if (d0 == 0x100) {
        BossApproach();
        wr16(v_stageStep, rd16(v_stageStep) - 2);
        wr16(obj + 0x54, 0xFFF0);
    } else if ((int16_t)(d0 - 0x100) >= 0) {
        wr16(obj + 0x4E, 0);
    } else if ((int16_t)(d0 - 0xE0) >= 0) {
    } else if (d0 == 0x80) {
        wr16(obj + 0x54, 0xFFE8);
    } else if ((int16_t)(d0 - 0x80) >= 0) {
        wr16(obj + 0x4E, 0);
    } else if ((int16_t)(d0 - 0x40) >= 0) {
    } else {
        wr16(obj + 0x4E, 0);
    }
    ViblackSceneDebris(obj);
    int16_t tilt = (int16_t)rd16(obj + 0x52), end = (int16_t)rd16(obj + 0x54);
    if (!end) return;
    ViblackTiltStep(obj, end, tilt);
}

/* $043F66. State $1C, the swing -$4C, +$4E 0, debris, the scene and the flash. */
void ViblackTiltBack(uint16_t obj)
{
    wr16(obj + 0x54, 0xFFB4);
    wr16(obj + 0x4E, 0);
    ViblackSceneDebris(obj);
}

/* $043F74. State $1E, the pieces falling, the scene and the flash, the tilt toward the
 * swing's end while it lasts, over, the rows, the boss hidden (+2 $1000), the cells
 * $60A45441 queued, the register mirror $F7E7 and the scroll modes 0, the stage's back
 * colours. */
void ViblackGone(uint16_t obj)
{
    ViblackDebrisFall(obj);
    ViblackSceneFlash(obj);
    int16_t tilt = (int16_t)rd16(obj + 0x52), end = (int16_t)rd16(obj + 0x54);
    if (end) {
        ViblackTiltStep(obj, end, tilt);
        return;
    }
    ViblackTiltRows((uint16_t)tilt, obj);
    wr16(obj + 2, 0x1000);
    QueueCells4(0x60A45441);
    wr8(0xF7E7, 0);
    wr8(v_scrollModeA, 0);
    wr8(v_scrollModeB, 0);
    uint32_t copy;
    LoadColours(STAGE_COLOURS, &copy);
}

/* $04398C. Type $2B8, Viblack, the boss of stage 15. Past state 0, +$4E counting, the hit
 * flash on its colours, +$5E its x on the map, beaten (health 0, no flash under way) its
 * defeat starts. Then its state (the table at $439DC). */
void Viblack(uint16_t obj)
{
    /* charged by instruction (the 68000's times), paid before each call */
    if (rd16(obj + 4)) {
        wr16(obj + 0x4E, rd16(obj + 0x4E) + 1);
        cpu_charge_insn(12 + 12 + 16 + 8 + 4 + 20);
        FlashColours(VIBLACK_FLASH);
        wr16(obj + 0x5E, rd16(v_camX) + rd16(obj + 0x10));
        uint32_t c = 12 + 12 + 12 + 8 + 16;
        if (bit8(v_flashFlags, 2)) c += 10;
        else if (c += 8 + 16, bit8(v_flashFlags, 1)) c += 10;
        else if (c += 8 + 12, rd16(v_bossHealth)) c += 12;
        else {
            cpu_charge_insn(c + 10);
            ViblackDefeatStart(obj);
            return;
        }
        cpu_charge_insn(c + 12 + 14 + 16 + 8);
    } else {
        cpu_charge_insn(12 + 10 + 12 + 14 + 16 + 8);
    }
    BossState(obj, VIBLACK_STATES, 0x0439FC);
}
