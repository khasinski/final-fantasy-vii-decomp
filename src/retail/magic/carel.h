#ifndef MAGIC_CAREL_H
#define MAGIC_CAREL_H

#include "effect.h"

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

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define SPARK_CLUT(row) (0x7807 + ((row) << 6)) // x 112, y 480 + row
#define SPARK_TPAGE 0x3A

extern MagicSparkEffect g_BattleEffectSlots[];

s32 BattleCountSetBits(s32 mask);
void MagicUpdateSparks(void);
void MagicUpdateMixedSparks(void);
void MagicUpdateTwoSparks(void);

#endif
