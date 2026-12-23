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

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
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
    s16 pad0C[2];
    s16 scale;
    s16 growth;
    s16 height;
    s16 fall;
    s16 pad18;
    s16 step;
    s16 pad1C[2];
} MagicIceEffect;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angles[2];
    s16 scale;
    s16 growth;
    s16 length;
    s16 speed;
    s16 duration;
    s16 step;
    s16 pad1C[2];
} MagicSpikeEffect;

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

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[7];
    s16 first;
    s16 pad1C[2];
} MagicSnowEffect;

typedef struct {
    SVECTOR pos;
    s16 velocity[3];
    s16 rise;
} MagicFlake;

extern s32 g_MagicCrystal[];
extern s32 g_MagicRock[];
extern MagicShard g_MagicCrystalShards[];
extern MagicShard g_MagicRockShards[];
extern MagicFlake g_MagicFlakes[FLAKE_COUNT];
extern s32 g_MagicTargets;
extern SVECTOR g_MagicCenter;

void* MagicAddIce(MagicIceWork* work, s32 depth);
void* MagicAddShards(MagicIceWork* work, s32 depth);
void MagicInitShards(MagicIceWork* work);
s32 BattleEntityGetStereoPan(s32 targets);

#endif
