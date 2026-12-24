#ifndef MAGIC_BRIZAG_SPIKE_H
#define MAGIC_BRIZAG_SPIKE_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angles[2];
    s16 scale;
    s16 pad12;
    s16 length;
    s16 speed;
    s16 duration; // of a spike; of the attack: not 0 when the ice bursts instead of falling apart
    s16 step; // of the attack: the round of spikes
    s16 pad1C[2];
} MagicIceEffect;

extern MagicIceEffect g_BattleEffectSlots[];

void MagicDrawSpike(void);
void MagicDrawFadingSpike(void);

#endif
