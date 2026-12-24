#ifndef MAGIC_BRIZAG2_H
#define MAGIC_BRIZAG2_H

#include "effect.h"
#include "ice_effect.h"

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

#define FLAKE_COUNT 222

typedef struct {
    u16 count;
    u16 tpage;
} MagicFaceList;

typedef struct {
    u16 vertices[3];
    u16 shade; // the upper byte: bits of the primitive's code
    u32 uv0;   // with the palette
    u16 uv1;
    u16 uv2;
} MagicTexturedTriangle;

typedef struct {
    u16 vertices[4];
    u32 uv0; // with the palette
    u16 uv1;
    u16 uv2;
    u16 uv3;
    u16 shade; // the upper byte: bits of the primitive's code
} MagicTexturedQuad;

typedef struct {
    u16 vertices[3];
    u16 pad;
    u32 colors[3];
} MagicShadedTriangle;

typedef struct {
    u16 vertices[4];
    u32 colors[4];
} MagicShadedQuad;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    union {
        VECTOR direction;
        s16 params[8]; // of the spawner; [2]: size
    } u;
    s16 scale;
    s16 speed;
} MagicNeedleEffect;

#define FLARE_PARTS 10 // each: sprite, place on the line, size

typedef struct {
    SVECTOR pos;
    s16 velocity[3];
    s16 rise;
} MagicFlake;

extern s32 g_MagicCrystal[];
extern s32 g_MagicRock[];
extern MagicShard g_MagicCrystalShards[];
extern MagicShard g_MagicRockShards[];
extern s32 g_MagicFlareParts[FLARE_PARTS * 3];
extern MagicFlake g_MagicFlakes[FLAKE_COUNT];
extern s32 g_MagicTargets;
extern SVECTOR g_MagicCenter;

void* MagicAddIce(MagicIceWork* work, s32 depth);
void* MagicAddShards(MagicIceWork* work, s32 depth);
void MagicInitShards(MagicIceWork* work);

#endif
