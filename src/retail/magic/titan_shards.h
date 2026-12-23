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

// In the scratchpad.
#define SHARD_VERTICES ((SVECTOR*)0x1F800200)
#define SHARD_MATRIX ((MATRIX*)0x1F800228)
#define SHARD_CORNERS ((SVECTOR**)0x1F800248)

extern s32 g_MagicStoneModel[];        // the size of the vertex pool, then the pool
extern SVECTOR g_MagicStoneVertices[]; // that pool, the raised ground
extern s32 g_MagicPlateSize;           // the start of the model of the plate

void* MagicAddShards(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, MATRIX* view, MagicShard* shard);

#endif
