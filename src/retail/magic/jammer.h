#ifndef RETAIL_MAGIC_JAMMER_H
#define RETAIL_MAGIC_JAMMER_H

#include "effect.h"

// Chips fly from the caster to the target, which a pulse and puffs of smoke surround (jammer, jammer2).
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

#define CHIP_KINDS 7
#define PUFF_KINDS 3
#define PUFF_SPREAD 600

void MagicDrawPuff(void);
void MagicDrawPulse(void);
void MagicDrawChip(void);
void MagicUpdateAttack(void);

#endif
