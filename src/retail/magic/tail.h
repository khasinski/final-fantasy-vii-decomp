#ifndef MAGIC_TAIL_H
#define MAGIC_TAIL_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // or the target
    s16 roll;
    s16 type; // or the yaw
    s32 pad18;
    s16 target;
    s16 caster;
} MagicTailEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define CURRENT_DETACHED (&g_BattleDetachedSlots[g_BattleDetachedCursor])
#define DUST_FRAMES 24
#define SPIKE_FRAMES 8
#define SPIKE_COUNT 12
#define BEAM_FRAMES 4
#define BEAM_LENGTH 2600
#define RING_FRAMES 30
#define SWEEP_FRAMES 15
#define UPDATE_FRAMES 45

extern MagicTailEffect g_BattleEffectSlots[];
extern MagicTailEffect g_BattleDetachedSlots[];

void MagicDrawDebris(void);
void MagicDrawDust(void);
void MagicDrawSequence(void);

#endif
