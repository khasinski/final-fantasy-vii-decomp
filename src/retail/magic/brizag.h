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
    s32 opz;   // while preparing the faces: how late they come loose
    s32 lag;   // makes the loose faces rise faster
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

// A face that comes loose, turns and rises.
typedef struct {
    SVECTOR center; // pad: the frame it comes loose in
    s16 angles[3];
    s16 age;
    s16 spinX;
    s16 height;
    s16 spinZ;
    s16 rise; // for each frame, negative
} MagicFallingShard;

// A face that flies off along its normal.
typedef struct {
    s16 offset[3];
    s16 pad6;
    s16 velocity[3];
    s16 padE;
    s16 drag[3];
    s16 pad16;
} MagicBurstShard;

// The ice falls apart or bursts, never both at once.
typedef union {
    MagicFallingShard falling;
    MagicBurstShard burst;
} MagicShard;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angles[2];
    s16 scale;
    s16 pad12;
    s16 length;
    s16 speed;
    s16 burst; // or a duration
    s16 step;
    s16 pad1C[2];
} MagicIceEffect;

extern s32 g_MagicIce[];
extern MagicShard g_MagicShards[];
extern s32 g_MagicTargets;
extern SVECTOR g_MagicCenter;

void MagicInitFalling(MagicIceWork* work);
void MagicInitBurst(MagicIceWork* work);
void* MagicAddFalling(MagicIceWork* work, s32 frame);
void* MagicAddBurst(MagicIceWork* work, s32 frame);

#endif
