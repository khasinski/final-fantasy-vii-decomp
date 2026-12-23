#ifndef MAGIC_PHOENIX_H
#define MAGIC_PHOENIX_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 spin;
    s16 pad18[4];
} MagicSpriteEffect;

extern MagicSpriteEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView;

MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);

#endif
