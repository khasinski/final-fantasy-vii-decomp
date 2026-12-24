#ifndef RETAIL_MAGIC_RMISSILE_H
#define RETAIL_MAGIC_RMISSILE_H

#include "effect.h"

// The attack or one of its missiles.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 yaw;
    s16 pad16;
    s16 picture; // of the debris and the dust
    s16 lift;  // of a missile that leaves the tube
    s16 target;
    s16 caster;
} MagicMissileEffect;

extern MagicMissileEffect g_BattleEffectSlots[];
extern MagicMissileEffect g_BattleDetachedSlots[];

void MagicUpdateAttack(void);
void MagicDrawBlast(void);
void MagicDrawWhirl(void);

#endif
