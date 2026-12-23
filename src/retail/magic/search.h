#ifndef RETAIL_MAGIC_SEARCH_H
#define RETAIL_MAGIC_SEARCH_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR targetPos; // of a beam: its yaw is in vy
    s16 scale;
    s16 index;
    s16 target;
    s16 pad1A;
    s16 length;
    s16 pad1E;
} MagicSightEffect;

extern MagicSightEffect g_BattleEffectSlots[];
extern MATRIX g_MagicBeamBasis;

s32 MagicDrawSight(void);

#endif
