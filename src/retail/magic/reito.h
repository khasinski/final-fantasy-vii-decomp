#ifndef MAGIC_REITO_H
#define MAGIC_REITO_H

#include "model_prims_scatter.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the path: the target's place
    s16 pad14[2];
    s16 angle;
    s16 radius;
    s16 target;
    s16 pad1E;
} MagicFreezeEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define SHARD_COUNT 80
#define FALL_FRAME 30

extern MagicFreezeEffect g_BattleEffectSlots[];
extern MATRIX g_MagicHeading; // from the caster to the target

void MulMatrix0(MATRIX* m0, MATRIX* m1, MATRIX* m2);
void MagicSortShards(void);
void MagicDrawOrbitSpark(void);
void MagicUpdatePath(void);

#endif
