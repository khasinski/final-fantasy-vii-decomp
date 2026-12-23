#ifndef MAGIC_DEADSEF_H
#define MAGIC_DEADSEF_H

#include "effect.h"

// The model of Sephiroth falls apart into its single faces.
#define DEAD_SHARDS 2428
#define DEAD_ACTOR 4

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    SVECTOR corners[4]; // around the centre
} MagicShard;

typedef struct {
    s16 time;
    s16 speed;
} MagicShardStart;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR angles;
    s16 size;
    s16 spin;
    s16 pad18[4];
} MagicEffectSlot;

extern MagicEffectSlot g_BattleEffectSlots[];
extern MagicShard g_MagicShards[DEAD_SHARDS];
extern SVECTOR g_MagicShardPos[DEAD_SHARDS];
extern s16 g_MagicShardFade[DEAD_SHARDS];
extern MagicShardStart g_MagicShardStart[DEAD_SHARDS];
extern MATRIX g_MagicActorMatrix;
extern SVECTOR g_MagicLight;
extern SVECTOR g_MagicActorPos;

void MagicMoveShards(s32 now);
void* MagicAddShardPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, MagicShard** shards,
    SVECTOR** places, s16** fades);
void MagicUpdateFlicker(void);
void MagicAddRays(void);
void MagicAddFlashes(void);
void MagicSplitActor(void);
void MagicDrawShards(void);
void MagicDrawWhite(void);

#endif
