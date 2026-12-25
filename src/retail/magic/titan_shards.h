#ifndef MAGIC_TITAN_SHARDS_H
#define MAGIC_TITAN_SHARDS_H

#include "model_prims.h"
#include <psxsdk/inline_o.h>
#include <psxsdk/gtemac.h>

#define SHARD_FADE_START 0x800
#define SHARD_FADE_END 0x1000

// One face of the ground, thrown up on its own.
typedef struct {
    s16 fade;
    s16 pad2;
    SVECTOR pos;
    SVECTOR velocity;
    SVECTOR rotation;
    SVECTOR spin;
} MagicShard;

#define STONES 171
#define PLATE_PIECES 204

extern s32 g_MagicGroundModel[];        // the size of the vertex pool, then the pool
extern SVECTOR g_MagicStoneVertices[]; // the ground when it is raised
extern MagicShard g_MagicStones[STONES];
extern s32 g_MagicPlateModel[];
extern SVECTOR g_MagicPlateVertices[]; // the pool of g_MagicPlateModel, behind its size
extern MagicShard g_MagicPieces[PLATE_PIECES];

// In the scratchpad.
typedef struct {
    SVECTOR vertices[5]; // the corners of the face relative to its middle; the last one is the middle
    MATRIX matrix;
    SVECTOR* corners[4]; // in the vertex pool
} ShardWork;

#define SHARD_WORK ((ShardWork*)0x1F800200)

void* MagicAddLandingShards(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, MATRIX* view,
                            MagicShard* shard);
void* MagicAddShards(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, MATRIX* view, MagicShard* shard);

#endif
