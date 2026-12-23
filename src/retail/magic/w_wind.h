#ifndef RETAIL_MAGIC_W_WIND_H
#define RETAIL_MAGIC_W_WIND_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 target;
    s16 pad06;
    SVECTOR pos;
    SVECTOR rotation; // the way it flies
    s16 speed;
    s16 scale;
    s16 spin;
    s16 pad1E;
} MagicSparkleEffect;

extern MagicSparkleEffect g_BattleEffectSlots[];
extern s32 g_MagicSparkleCount;
extern s32 g_MagicTargets;

void MagicUpdateSparkles(void);

#endif
