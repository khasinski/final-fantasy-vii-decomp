#ifndef MAGIC_TAIL_H
#define MAGIC_TAIL_H

#include "effect.h"
#include "hit_draw.h"

// One layout for the parts of tail and thunder2; jibaku2 shares the spikes.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // or the place that is struck
    s16 roll;
    s16 type; // which picture or animation; of a spike the yaw
    s32 pad18;
    s16 target;
    s16 caster;
} MagicTailEffect;

#define SPIKE_FRAMES 8
#define SPIKE_COUNT 12
#define BEAM_FRAMES 4
#define BEAM_LENGTH 2600
#define FUNNEL_FRAMES 30
#define HIT_FRAMES 30
#define SWEEP_FRAMES 15
#define UPDATE_FRAMES 45

extern MagicTailEffect g_BattleEffectSlots[];
extern MagicTailEffect g_BattleDetachedSlots[];

void MagicDrawDust(void);

#endif
