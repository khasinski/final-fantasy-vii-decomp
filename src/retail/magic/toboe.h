#ifndef RETAIL_MAGIC_TOBOE_H
#define RETAIL_MAGIC_TOBOE_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 scale;
    s16 pad16;
    s16 target;
    s16 pad1A[3];
} MagicWaveEffect;

extern MagicWaveEffect g_BattleEffectSlots[];

void MagicDrawStar(void);
void MagicDrawRing(void);
void MagicDrawPulse(void);
void MagicUpdateWaves(void);
void MagicSpawnWaves(s32 target, s32 caster);

#endif
