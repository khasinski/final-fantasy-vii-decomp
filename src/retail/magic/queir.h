#ifndef MAGIC_QUEIR_H
#define MAGIC_QUEIR_H

#include "effect.h"
#include "model_prims.h"

// The piece of ground that breaks up under the targets.
#define GROUND_RADIUS 1900
#define SHARD_FADE_START 7

// One face of the ground, thrown up on its own.
typedef struct {
    SVECTOR pos;      // pad: when it goes, the further from the middle the later
    SVECTOR rotation; // pad: how long it has been flying
    s16 spinX;
    s16 height;
    s16 spinZ;
    s16 speed;
} MagicShard;

// The renderer's variables, in the scratchpad.
typedef struct {
    s32* model;
    u_long* ot;
    s32 otLen;
    void* prim;
    u32 tpage; // in the upper half
    s32 opz;
    s32 pad18;
    s32 otz;
    s32 pad20;
    s32 faces; // looked at so far
    MATRIX view;
    MATRIX matrix; // of the shard
    u8 pad68[0x10];
    VECTOR offset;
    SVECTOR pos; // of the ground
    SVECTOR vertices[4];
    SVECTOR middle;
} GroundWork;

#define GROUND_WORK ((GroundWork*)0x1F800000)

extern MagicShard g_MagicShards[];

void MagicBreakGround(GroundWork* work);
void* MagicAddGround(GroundWork* work, s32 frame);

#endif
