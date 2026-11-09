/* Pieces the stages' flows and the bosses scatter, sparks of type $1A8 thrown from a point,
 * and the chunks of a stage redrawn. Alien Soldier's own code. */
#include "game.h"

#define SPARK_SPEEDS 0x00E2D6u           /* 4 x speeds (longs), then 4 y speeds, the four sparks' */
#define SINE 0x01B514u                   /* words, the sine (at -$80, by the angle) and cosine */

/* $00E28A. Four sparks of type $1A8 (the picture $1A0E96, the shots' priority plus $4000) at
 * (x, y) in bucket `bucket`, each with its speeds from the table at $E2D6, in free or spare
 * slots while there are any. */
void FourSparksBucket(uint8_t bucket, uint16_t x, uint16_t y)
{
    uint16_t slot, type;
    for (uint16_t i = 0; i < 16; i += 4) {
        if (!FreeOrSpareSlot(&slot, &type)) return;
        Spark1A8(slot);
        wr32((uint16_t)(slot + 8), 0x1A0E96u);
        wr16((uint16_t)(slot + 0xE), (uint16_t)(rd16(v_shotPriority) + 0x4000));
        wr16((uint16_t)(slot + 0x10), x);
        wr16((uint16_t)(slot + 0x14), y);
        wr8((uint16_t)(slot + 0x20), bucket);
        wr32((uint16_t)(slot + 0x18), rom32(SPARK_SPEEDS + i));
        wr32((uint16_t)(slot + 0x1C), rom32(SPARK_SPEEDS + 0x10 + i));
    }
}

/* $00E288. FourSparksBucket in bucket 8. */
void FourSparks(uint16_t x, uint16_t y)
{
    FourSparksBucket(8, x, y);
}

/* $00E2F6. A spark of type $1A8 at (x, y) in bucket 8, going off at the angle (its speeds the
 * sine and cosine times 8) in a free slot (Z when one was found). */
int SparkAtAngle(uint16_t angle, uint16_t x, uint16_t y)
{
    uint16_t slot, type;
    if (!FreeSlot28Down(&slot, &type)) return 0;
    Spark1A8(slot);
    wr8((uint16_t)(slot + 0x21), 0);
    wr32((uint16_t)(slot + 8), 0x1A0E96u);
    wr16((uint16_t)(slot + 0xE), (uint16_t)(rd16(v_shotPriority) + 0x4000));
    wr16((uint16_t)(slot + 0x10), x);
    wr16((uint16_t)(slot + 0x14), y);
    wr8((uint16_t)(slot + 0x20), 8);
    uint32_t a = (uint32_t)(int32_t)(int16_t)angle;
    int32_t sx = (int32_t)(int16_t)rom16(SINE - 0x80 + a);
    int32_t sy = (int32_t)(int16_t)rom16(SINE + a);
    wr32((uint16_t)(slot + 0x1C), (uint32_t)(sx << 3));
    wr32((uint16_t)(slot + 0x18), (uint32_t)(sy << 3));
    return 1;
}

/* $00F752. Stage 22's chunks redrawn from the descriptors at $F76A (by columns) and $F778. */
void RedrawStage22Chunks(void)
{
    DrawChunksByColumn(0x00F76Au);
    DrawChunks(0x00F778u);
}
