#ifndef MAGIC_DETHPER_H
#define MAGIC_DETHPER_H

#include "model_prims.h"

// One face of the model, flying off on its own.
typedef struct {
    SVECTOR unused;
    SVECTOR offset;
    SVECTOR velocity;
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
    s32 pad28;
    s32 emblem;
    u8 pad30[0x50];
    VECTOR edges[2];
    VECTOR normal;
    u8 padB0[8];
    SVECTOR vertices[4];
} ShatterWork;

#define SHATTER_WORK ((ShatterWork*)0x1F800000)

// By how far the shard is away: x, y and z of the function
#define MOVE_VERTEX(n)                                                                                                 \
    work->vertices[n].vx += x;                                                                                         \
    work->vertices[n].vy += y;                                                                                         \
    work->vertices[n].vz += z;

extern MagicShard g_MagicShards[][24];

#define CORNER_COUNT 4
extern s16 g_MagicCornerFrames[CORNER_COUNT];

void MagicBreakModel(ShatterWork* work);
void* MagicAddShards(ShatterWork* work, s32 frame);

#endif
