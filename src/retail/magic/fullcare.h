#ifndef MAGIC_FULLCARE_H
#define MAGIC_FULLCARE_H

#include "effect.h"

#define COLORS 16
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

// Full Cure: rings of light open under the target, sparks rise from the ground, others circle
// down from above, and a pillar of light with a crawling texture closes over it.
typedef struct {
    s16 startFrame; // the target while the effect runs
    s16 frame;
    SVECTOR pos;
    s16 padC[10];
} MagicCureEffect;

extern MagicCureEffect g_BattleEffectSlots[];
extern u16 g_MagicPalettes[COLORS][COLORS]; // the colours, moved on by one more in each

#endif
