#ifndef RETAIL_MAGIC_DIVE_H
#define RETAIL_MAGIC_DIVE_H

#include "effect.h"

// The caster leaps from target to target, and water bursts where it dives.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the burst: its scale
    s16 yaw;
    s16 pad16[2];
    s16 hit;
    s16 target;
    s16 caster;
} MagicDiveEffect;

extern MagicDiveEffect g_BattleEffectSlots[];

void MagicUpdateDives(void);

void MagicUpdateDive(void);

#endif
