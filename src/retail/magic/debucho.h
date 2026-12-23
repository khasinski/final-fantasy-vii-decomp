#ifndef RETAIL_MAGIC_DEBUCHO_H
#define RETAIL_MAGIC_DEBUCHO_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 size;
    s16 pad16[5];
} MagicDebuchoEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define EFFECT_MODEL 3

extern MagicDebuchoEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView;
extern void* g_BattlePrim;

#endif
