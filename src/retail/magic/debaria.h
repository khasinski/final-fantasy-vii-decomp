#ifndef MAGIC_DEBARIA_H
#define MAGIC_DEBARIA_H

#include "model_prims.h"

#define SHARD_FRAMES 18

// One face of the barrier, flying off on its own.
typedef struct {
    SVECTOR center; // pad: the frame at which it breaks off
    SVECTOR angle;  // pad: the frames since then
    s16 spinX;
    s16 distance;
    s16 spinZ;
    s16 speed;
} MagicShard;

// The renderer's variables, in the scratchpad.
typedef struct {
    s32* model;
    u_long* ot;
    s32 otLen;
    POLY_G3* prim;
    u32 tpage; // in the upper half
    s32 opz;
    s32 pad18;
    s32 otz;
    s32 pad20;
    s32 faces; // looked at so far
    s32 pad28;
    s32 barrier;
    MATRIX view;
    MATRIX local;
    VECTOR scale;
    u8 pad80[0x18];
    SVECTOR vertices[3];
    u8 padB0[8];
    SVECTOR center;
} ShardWork;

#define SHARD_WORK ((ShardWork*)0x1F800000)

extern MagicShard g_MagicShards[][64];

void MagicRotMatrix(SVECTOR* angle, MATRIX* matrix, VECTOR* scale);
void MagicBreakBarrier(ShardWork* work);
void* MagicAddBarrier(ShardWork* work, s32 frame);

#endif
