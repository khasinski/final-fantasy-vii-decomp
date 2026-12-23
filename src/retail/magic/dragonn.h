#ifndef RETAIL_MAGIC_DRAGONN_H
#define RETAIL_MAGIC_DRAGONN_H

#include "effect.h"

#define TARGET_COUNT 10
#define RING_COUNT 8
#define SCRATCH_MODEL ((ModelRenderDesc*)0x1F800000)

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle;
    s16 spin;
    s16 size;
    s16 growth;
    s16 scale; // of the launcher: the size of the rings that open up
    s16 fade;
    s16 ring;
    s16 pad1A[3];
} MagicDragonEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

extern MagicDragonEffect g_BattleEffectSlots[];
extern s32 g_MagicTarget;

void MagicDrawDisc(void);
void MagicUpdateRings(void);
void MagicSpawnRings(void);

#endif
