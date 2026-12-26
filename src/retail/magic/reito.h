#ifndef MAGIC_REITO_H
#define MAGIC_REITO_H

#include "model_prims_scatter.h"
#include "launch.h"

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

#define SHARD_COUNT 80
#define FALL_FRAME 30
#define FLIGHT_FRAMES 8 // of a bolt, the same as in mgbeam.h

extern MagicFreezeEffect g_BattleEffectSlots[];
extern MATRIX g_MagicHeading;        // from the caster to the target
extern s32 g_MagicIceSize;           // of the vertex pool
extern SVECTOR g_MagicIceVertices[]; // the pool, the count of shards and the shards
extern s16 g_MagicShardOrder[SHARD_COUNT];
extern s16 g_MagicShardFalls[SHARD_COUNT];
extern SVECTOR g_MagicShardOffsets[SHARD_COUNT];

void MagicSortShards(void);
void MagicDrawOrbitSpark(void);
void MagicUpdatePath(void);
void MagicDrawMuzzle(void);
void MagicDrawBolt(void);
void MagicDrawIce(void);
void MagicDrawWind(void);

#endif
