#ifndef MAGIC_BRIZAG_SPIKE_H
#define MAGIC_BRIZAG_SPIKE_H

#include "effect.h"
#include "ice_spike.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angles[2];
    s16 scale;
    s16 pad12;
    s16 length;
    s16 speed;
    s16 duration; // of a spike; here: the ice bursts
    s16 step;
    s16 pad1C[2];
} MagicIceEffect;

extern MagicIceEffect g_BattleEffectSlots[];

void MagicDrawSpike(void);
void MagicDrawFadingSpike(void);

#endif
