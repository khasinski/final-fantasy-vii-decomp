#ifndef RETAIL_MAGIC_QUAKE_H
#define RETAIL_MAGIC_QUAKE_H

#include "effect.h"

// The crack that runs along the ground, its dust, or the controller that starts it.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // the target position in the controller and in the spikes
    s16 pad14;
    s16 shape; // or the place of a spike in the row
    s16 pad18[2];
    s16 target;
    s16 pad1E;
} MagicQuakeEffect;

extern MagicQuakeEffect g_BattleEffectSlots[];
extern MagicQuakeEffect g_BattleDetachedSlots[];
extern SVECTOR g_MagicPathStart;

void MagicDrawDebris(void);
void MagicDrawSequence(void);
void MagicDrawSpike(void);
void MagicUpdateCrack(void);

#endif
