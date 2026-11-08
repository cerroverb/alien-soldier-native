/* Objects of the range that belong to no boss. */
#include "game.h"

#define FALL_SCRIPT 0x02ABF0u       /* the script sub_2A614 gives a piece falling away */

/* $03F114. Type $350, a thing that falls (gravity $E00) and from y $14C bounces up at 4 a frame,
 * landed (BouncerLand). It is thrown off (its x speed turned round, y speed -2, the falling
 * script) while v_spawnDelay runs, when a shot hits it (with bit 4 of +$22, a piece from
 * sub_2BD00 is left at its place), or when it meets a solid tile on the way down. */
void Bouncer(uint16_t obj)
{
    if ((int16_t)rd16(v_spawnDelay) < 0) {
        if (bit8(obj + 0x22, 7)) {
            clr8(obj + 0x22, 7);
            if (bit8(obj + 0x22, 4)) {
                clr8(obj + 0x22, 4);
                uint16_t slot, type;
                if (FreeSlot28Down(&slot, &type)) {
                    DropHealthSmall(slot);
                    wr16(slot + 0x10, rd16(obj + 0x10));
                    wr16(slot + 0x14, rd16(obj + 0x14));
                }
            }
        } else {
            uint16_t x, y, word;
            if (!TileUnder(obj, &x, &y, &word)) {
                wr32(obj + 0x1C, rd32(obj + 0x1C) + 0xE00);
                if ((int32_t)rd32(obj + 0x1C) < 0) return;
                if ((int16_t)(rd16(obj + 0x14) - 0x14C) < 0) return;
                wr32(obj + 0x18, 0);
                wr32(obj + 0x1C, 0xFFFC0000);
                BouncerLand(obj);
                return;
            }
        }
    }
    wr16(obj + 0x18, (uint16_t)-rd16(obj + 0x18));
    wr16(obj + 0x1C, 0xFFFE);
    SpawnEffectSelf(obj, FALL_SCRIPT);
}

/* $03F182. Landed, the mapping $1A0E96, sub_2A79C, the attribute word $4000. */
void BouncerLand(uint16_t obj)
{
    wr32(obj + 8, 0x1A0E96);
    Spark88Self(obj);
    wr16(obj + 0xE, 0x4000);
}
