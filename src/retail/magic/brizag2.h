#ifndef MAGIC_BRIZAG2_H
#define MAGIC_BRIZAG2_H

#include "effect.h"
#include "ice_effect.h"

// A face of the ice that flies away on its own.
typedef struct {
    SVECTOR center;
    SVECTOR angles; // pad: 1 when it is not drawn any more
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
    s32 depthCue; // always 0, not read
    s32 tpage;    // in the upper half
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
    SVECTOR origin; // the center of the shard that is drawn
} MagicIceWork;

#define ICE_WORK ((MagicIceWork*)0x1F800000)

#define PUFF_COUNT 222

// The faces of a model stand in four lists, in this order. In front of each is the number of its faces, in the first
// list with the texture page in the upper half. The layout is that of the faces in model_prims.h, but this code reads
// the offsets of the vertices unsigned and the shade as one halfword.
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
    VECTOR direction;
    s16 scale;
    s16 speed;
} MagicPlumeEffect;

// Each has three words: its sprite, its place on the line (0x1000: the end) and its size. The code of the loop needs a
// flat array.
#define FLARE_PARTS 10

typedef struct {
    SVECTOR pos;     // pad: the size
    s16 velocity[3]; // of dust
    s16 rise;        // of a plume
} MagicPuff;

extern s32 g_MagicIceBasin[];
extern s32 g_MagicRock[];
extern MagicShard g_MagicBasinShards[];
extern MagicShard g_MagicRockShards[];
extern s32 g_MagicFlareParts[FLARE_PARTS * 3];
extern MagicPuff g_MagicPuffs[PUFF_COUNT]; // nothing fills them
extern s32 g_MagicTargets;
extern SVECTOR g_MagicCenter;

void* MagicAddIce(MagicIceWork* work, s32 depth);
void* MagicAddShards(MagicIceWork* work, s32 depth);
void MagicInitShards(MagicIceWork* work);
void MagicDrawFlare(void);
void MagicDrawBasin(void);
void MagicDrawRock(void);
void MagicDrawWave(void);
void MagicSpawnSpikes(void);
void MagicSpawnPlumes(void);
void MagicDrawArc(void);
void MagicUpdateAttack(void);
void MagicDrawPlume(void);
void MagicBeginAnimation(void);

#endif
