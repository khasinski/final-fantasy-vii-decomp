#ifndef MAGIC_CAREL_H
#define MAGIC_CAREL_H

#include "effect.h"
#include "effect_data.h"

// Sparks over the target. The entries of this overlay differ in the picture, the palette
// and the sound.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    u8 pad0C;
    u8 v;     // row of the sparks in the texture
    s16 clut;
    s16 size;
    s16 target;
    s16 bone;
    s16 tpage;
    s32 pad18[2];
} MagicSparkEffect;

#define SPARK_CLUT(row) getClut(112, 480 + (row))
#define SPARK_TPAGE TPAGE(0, 1, 640, 256)

extern MagicSparkEffect g_BattleEffectSlots[];

s32 BattleCountSetBits(s32 mask);
void MagicUpdateSparks(void);
void MagicUpdateMixedSparks(void);
void MagicUpdateTwoSparks(void);

#endif
