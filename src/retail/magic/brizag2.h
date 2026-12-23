#ifndef MAGIC_BRIZAG2_H
#define MAGIC_BRIZAG2_H

#include "effect.h"

// A face of the ice that flies away on its own.
typedef struct {
    SVECTOR center;
    s16 angles[3];
    s16 done;
    SVECTOR spin;
    SVECTOR offset;
    s16 velocity[3];
    s16 gravity;
} MagicShard;

// The renderer's variables, in the scratchpad.
typedef struct {
    s32* model;
    u_long** ot;
    s32 otLen;
    void* prim;
    s32 depthCue;
    s32 tpage; // in the upper half
    s32 opz;
    s32 pad1C;
    s32 otz;
    long flag;
    s32 grey;
    MagicShard* shards;
    s32 pad30;
    MATRIX view;
    MATRIX matrix;
    VECTOR scale;
    VECTOR direction;
    VECTOR axis;
    s32 padA4[4];
    SVECTOR center; // of the burst
    SVECTOR vertices[4];
    SVECTOR origin;
} MagicIceWork;

#define ICE_WORK ((MagicIceWork*)0x1F800000)

void* MagicAddIce(MagicIceWork* work, s32 depth);
void* MagicAddShards(MagicIceWork* work, s32 depth);
void MagicInitShards(MagicIceWork* work);

#endif
