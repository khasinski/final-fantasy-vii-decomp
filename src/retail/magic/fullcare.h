#ifndef MAGIC_FULLCARE_H
#define MAGIC_FULLCARE_H

#include "effect.h"

#define COLORS 16

// Full Cure: rings of light open under the target, sparks rise from the ground, others circle
// down from above, and a pillar of light whose colours crawl narrows around it.

extern EffectPosSlot g_BattleEffectSlots[];
extern u16 g_MagicPalettes[COLORS][COLORS]; // the colours, moved on by one more in each

void MagicClearParticles(void);
void MagicUpdateParticles(void);

#endif
