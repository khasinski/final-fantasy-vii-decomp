#ifndef MAGIC_BRAND_H
#define MAGIC_BRAND_H

#include "effect.h"

// Two crossed slashes and a stab, then the ground cracks: dust, a pillar of rings and a wave.
typedef struct {
    s16 startFrame; // of the attack: its target; of what is only drawn: the picture
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of a slash: its rotation
    s16 depth;
    s16 size;
    s16 pad18[4];
} MagicBrandEffect;

extern MagicBrandEffect g_BattleEffectSlots[];

#endif
