#ifndef MAGIC_JAKI_H
#define MAGIC_JAKI_H

#include "effect.h"

typedef struct {
    s16 startFrame; // the attack keeps its target here
    s16 frame;
    SVECTOR pos;
    s16 pad0C[10];
} MagicJakiEffect;

#define ATTACK_FRAMES 35

extern MagicJakiEffect g_BattleEffectSlots[];
extern s32 g_MagicTargets;
extern s32 g_MagicSparkCount;
extern s32 g_MagicStreakCount;

void MagicClearParticles(void);
void MagicUpdateParticles(void);
void MagicUpdateFlashes(void);

#endif
