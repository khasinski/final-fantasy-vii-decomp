#ifndef RETAIL_MAGIC_QUAKE_H
#define RETAIL_MAGIC_QUAKE_H

#include "effect.h"
#include "hit_draw.h"

// The crack that runs along the ground, its dust, or the controller that starts it.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the crack; in the controller the place of the target, in a spike its own place
    s16 pad14;
    s16 shape; // or the place of a spike in the row
    s16 pad18[2];
    s16 target;
    s16 pad1E;
} MagicQuakeEffect;

extern MagicQuakeEffect g_BattleEffectSlots[];
extern MagicQuakeEffect g_BattleDetachedSlots[];
extern SVECTOR g_MagicPathStart;

void MagicDrawSpike(void);
void MagicUpdateCrack(void);

#endif
