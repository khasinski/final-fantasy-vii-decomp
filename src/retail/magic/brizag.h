#ifndef MAGIC_BRIZAG_H
#define MAGIC_BRIZAG_H

#include "effect.h"

typedef struct {
    u16 vertices[3];
    u16 pad;
    CVECTOR colors[3];
} MagicIceFace;

// The renderer's variables, in the scratchpad.
typedef struct {
    s32* model;
    u_long** ot;
    s32 otLen;
    void* prim;
    s32 tpage; // in the upper half
    s32 opz;   // while preparing the faces: how fast they come loose
    s32 lag;
    s32 otz;
    s32 pad20;
    s32 shard; // index of the next face
    s32 age;
    MATRIX view;
    MATRIX matrix;
    VECTOR scale;
    VECTOR edges[2];
    VECTOR normal;
    SVECTOR pos;
    SVECTOR vertices[4];
    SVECTOR center;
} MagicIceWork;

#define ICE_WORK ((MagicIceWork*)0x1F800000)

void MagicInitFalling(MagicIceWork* work);
void MagicInitBurst(MagicIceWork* work);
void* MagicAddFalling(MagicIceWork* work, s32 frame);
void* MagicAddBurst(MagicIceWork* work, s32 frame);

#endif
