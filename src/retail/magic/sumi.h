#ifndef RETAIL_MAGIC_SUMI_H
#define RETAIL_MAGIC_SUMI_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 size; // of a drop: which of the sizes in g_MagicInkSizes
    s16 kind;
    s16 target;
    s16 pad1A[3];
} MagicInkEffect;

extern MagicInkEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicSplash;

void MagicDrawSplash(void);

#endif
