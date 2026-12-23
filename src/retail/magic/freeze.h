#ifndef MAGIC_FREEZE_H
#define MAGIC_FREEZE_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
// Scratchpad work area
#define SCRATCH_MATRIX ((MATRIX*)0x1F800000)

typedef struct {
    s16 startFrame; // of a flake: when it was made
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 growth;
    s16 pad18[4];
} MagicFreezeEffect;

extern MagicFreezeEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicCenter;

#endif
