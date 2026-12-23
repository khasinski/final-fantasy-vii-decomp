#ifndef MAGIC_JAKI_H
#define MAGIC_JAKI_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame; // the attack keeps its target here
    s16 frame;
    SVECTOR pos;
    s16 padC[10];
} MagicJakiEffect;

extern MagicJakiEffect g_BattleEffectSlots[];
extern s32 g_MagicSparkCount;
extern s32 g_MagicStreakCount;

void MagicClearParticles(void);
void MagicUpdateParticles(void);

#endif
