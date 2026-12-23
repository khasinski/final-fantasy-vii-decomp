#ifndef RETAIL_MAGIC_SCOPE_H
#define RETAIL_MAGIC_SCOPE_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR targetPos; // of a beam: its rotation
    s16 scale;
    s16 index;
    s16 length;
    s16 animation; // of a flash: which one runs
    s16 pad1C[2];
} MagicSightEffect;

extern MagicSightEffect g_BattleEffectSlots[];
extern MATRIX g_MagicBeamBasis;

// Returns nothing that is set or used, but the original has a result type.
s32 MagicDrawSight(void);

#endif
