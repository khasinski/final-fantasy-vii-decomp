#ifndef RETAIL_MAGIC_CROSS_H
#define RETAIL_MAGIC_CROSS_H

#include "effect.h"

// Northern Cross and Southern Cross.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 padC[4];
    s16 angle;
    s16 kind; // the way a falling light turns, or the picture of a flash
    s16 radius;
    s16 pad1A[3];
} MagicCrossEffect;

extern MagicCrossEffect g_BattleEffectSlots[];
extern MagicCrossEffect g_BattleDetachedSlots[];

#endif
