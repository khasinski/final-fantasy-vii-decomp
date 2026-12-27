#ifndef MAGIC_NADARE_H
#define MAGIC_NADARE_H

#include "model_prims_scatter.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the update: the targets' centre
    s16 pad14[4];
    s16 caster; // set, never read
    s16 pad1E;
} MagicAvalancheEffect;

#define SHARD_COUNT 36
#define FALL_FRAME 30
#define FALLS_PER_FRAME 2 // shards
#define ICE_FRAMES 60
#define WAVE_FRAMES 50
#define UPDATE_FRAMES 100

extern MagicAvalancheEffect g_BattleEffectSlots[];
extern s16 g_MagicSide; // the way from the caster to the targets along z: 1 or -1

s32 MagicSortShards(void);
void MagicDropShards(void);
void MagicDrawIce(void);
void MagicDrawSnow(void);

void MagicDrawWave(void);

// Scene state and timing
extern s32 g_MagicIceSize; // of the vertex pool
extern s16 g_MagicShardOrder[SHARD_COUNT];
extern s16 g_MagicShardFalls[SHARD_COUNT];
extern s16 g_MagicNextShard;
extern s32 g_MagicIceMistFrames;
extern s32 g_MagicSnowFrames;

// Positions and transforms
extern SVECTOR g_MagicIceVertices[]; // the pool, the count of shards and the shards
extern SVECTOR g_MagicShardOffsets[SHARD_COUNT];
extern SVECTOR g_MagicIceAngles;
extern VECTOR g_MagicIceScale;

// Models, sprites and animation frames
extern SpriteRenderDesc g_MagicIceMist;
extern ModelRenderDesc g_MagicIce;
extern SpriteRenderDesc g_MagicSnow;

#endif
