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
