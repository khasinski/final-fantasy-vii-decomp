#ifndef RETAIL_MAGIC_SEED_H
#define RETAIL_MAGIC_SEED_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

// Two seeds a frame fly at the target, bounce off and fall to the ground.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 shape;        // of a seed
    s16 depth;        // of a puff
    s16 yaw;
    s16 pitch;
    s16 target;
    s16 pad1E;
} MagicSeedEffect;

extern MagicSeedEffect g_BattleEffectSlots[];

void MagicDrawPuff(void);
void MagicSpawnPath(s32 target, s32 caster);

#endif
