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
extern s32 g_MagicIceSize; // of the vertex pool
extern SVECTOR g_MagicIceVertices[]; // the pool, the count of shards and the shards
extern s16 g_MagicShardOrder[SHARD_COUNT];
extern s16 g_MagicShardFalls[SHARD_COUNT];
extern SVECTOR g_MagicShardOffsets[SHARD_COUNT];

void MulMatrix0(MATRIX* m0, MATRIX* m1, MATRIX* m2);
void MagicSortShards(void);
void MagicDrawOrbitSpark(void);
void MagicUpdatePath(void);
void MagicDrawMuzzle(void);
void MagicDrawBeam(void);
void MagicDrawIce(void);
void MagicDrawWind(void);

#endif
