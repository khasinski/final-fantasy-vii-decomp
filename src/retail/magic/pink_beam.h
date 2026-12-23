#ifndef RETAIL_MAGIC_PINK_BEAM_H
#define RETAIL_MAGIC_PINK_BEAM_H

#include "effect.h"

#define SPARK_COUNT 200
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

// A beam with sparks that turn around it.
typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicSpark;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation; // of the sparks: how far they fly in a frame
    s16 angle;
    s16 pad16;
    s16 length;
    s16 growth;
    s16 pad1C[2];
} MagicBeamEffect;

extern MagicBeamEffect g_BattleEffectSlots[];
extern MagicSpark g_MagicSparks[SPARK_COUNT];

MagicSpark* MagicNewSpark(void);
void MagicDrawSparks(MagicBeamEffect* effect);

#endif
