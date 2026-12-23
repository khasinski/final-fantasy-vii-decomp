#ifndef RETAIL_MAGIC_YAMI_H
#define RETAIL_MAGIC_YAMI_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 angle;
    s16 pad16;
    s16 spin; // set at random, not used
    s16 rise;
    s16 target;
    s16 pad1E;
} MagicDarkEffect;

extern MagicDarkEffect g_BattleEffectSlots[];

void MagicDrawPuff(void);

#endif
