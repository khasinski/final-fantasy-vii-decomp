#ifndef RETAIL_MAGIC_SPARKLE_H
#define RETAIL_MAGIC_SPARKLE_H

#include "effect.h"

// Sparkles that fly out around a target (resist, esna, almighty, w_wind).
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
extern SVECTOR g_MagicDirection;
extern s32 g_MagicSparkleCount;

void MagicDrawSparkle(void);
void MagicUpdateSparkles(void);
void MagicSpawnSparkles(s32 target, s32 caster);

#endif
