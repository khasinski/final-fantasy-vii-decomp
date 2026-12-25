#ifndef MAGIC_JAKI_H
#define MAGIC_JAKI_H

#include "effect.h"

#define ATTACK_FRAMES 35

extern EffectPosSlot g_BattleEffectSlots[]; // MagicUpdateTarget keeps its target in startFrame
extern s32 g_MagicTargets;
extern s32 g_MagicSparkCount;
extern s32 g_MagicStreakCount;

void MagicClearParticles(void);
void MagicUpdateParticles(void);
void MagicUpdateFlashes(void);

#endif
