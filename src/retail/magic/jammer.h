#ifndef RETAIL_MAGIC_JAMMER_H
#define RETAIL_MAGIC_JAMMER_H

#include "effect.h"

// The attack, a chip or a puff.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 kind;
    s16 yaw;
    s16 scale;
    s16 pad1A;
    s16 target;
    s16 caster;
} MagicJammerEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

extern MagicJammerEffect g_BattleEffectSlots[];

void MagicUpdateAttack(void);

#endif
