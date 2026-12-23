#ifndef RETAIL_MAGIC_OSEN_H
#define RETAIL_MAGIC_OSEN_H

#include "effect.h"

#define TARGET_COUNT 10

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the targets are
    s16 pad14[3];
    s16 phase; // of the waves of a shot
    s16 pad1C[2];
} MagicShotEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

extern MagicShotEffect g_BattleEffectSlots[];
extern MagicShotEffect g_BattleDetachedSlots[];
extern s32 g_MagicTargets;

MATRIX* MagicSetSceneMatrix(SVECTOR* pos, SVECTOR* rotation, s16 size);
void MagicDrawBattleImpact(void);

#endif
