#ifndef RETAIL_MAGIC_HADES_H
#define RETAIL_MAGIC_HADES_H

#include "effect.h"

typedef struct {
    u8 u;
    u8 v;
} HadesUv;

// The renderers' variables, in the scratchpad.
typedef struct {
    s32* model;
    u_long* ot;
    s32 otShift;
    void* prim;
    s32 tpage;
    s32 opz;
    s32 pad18;
    s32 otz;
    s32 lastOtz;
    s32 flag;
    SVECTOR v[4]; // of the face, or offsets of the edges of a ribbon
    SVECTOR edge[4];
    s32 sxy[3];
    u8 pad74[0x14];
    s32 lastSxy[3];
    u8 pad94[0x14];
    s32 farColor;
    s32 color;
    s32 shaded;
    s32 lastShaded;
    s32 farColor2;
    s32 color2;
    s32 shaded2;
    s32 lastShaded2;
    SVECTOR rot;
    MATRIX mat;
    u8 padF0[0x20];
    VECTOR ray0;
    VECTOR ray1;
    HadesUv uv[4];
} HadesDrawCtx;

#define SCRATCHPAD ((HadesDrawCtx*)0x1F800000)

// The latest points of something that moves, oldest at the tail.
typedef struct {
    s32 head;
    s32 tail;
    s32 count;
    s32 capacity;
    s32 lastHead;
    SVECTOR* entries[64];
} HadesRingBuf;

typedef struct {
    s16 active;
    u8 pad02[0x16];
} HadesMistParticle;

extern SVECTOR g_MagicCircleVerts[];
extern s32 g_MagicCircleSxy[];
extern s32 g_MagicLastCircleSxy[];
extern HadesRingBuf g_MagicRingBufs[32];
extern SVECTOR g_MagicTrailPoints[32][64];
extern MATRIX g_MagicFogMat;
extern MATRIX g_MagicStageMat;
extern MATRIX g_MagicWorldMat;
extern MATRIX g_MagicCauldronMat;
extern MATRIX g_MagicCauldronWorldMat;
extern s32 g_MagicFogModel[];
extern s32 g_MagicCauldronModel[];
extern s32 g_MagicBoltFrames[4];
extern s32 g_MagicWaveFrames[2];
extern HadesMistParticle* g_MagicMistParticles;
extern void* g_BattlePrim;

void MagicAddWaveSegment(HadesDrawCtx* ctx, s32 step, s32 count);
void MagicAddTubeSegment(HadesDrawCtx* ctx, s32 step, s32 count, s32 sides);
void MagicAddCrestSegment(HadesDrawCtx* ctx, s32 step, s32 count);
void MagicAddRibbonSegment(HadesDrawCtx* ctx, s32 step, s32 count);
void MagicProjectTri(HadesDrawCtx* ctx, SVECTOR* v0, SVECTOR* v1, SVECTOR* v2);
void MagicPushTrailPoint(HadesRingBuf* trail, SVECTOR* point);
void* MagicDrawFogModel(HadesDrawCtx* ctx, s32 fade);
void* MagicDrawCauldronModel(HadesDrawCtx* ctx, s32 fade);
void MagicUpdateBolt(void);
void MagicUpdateWave(void);
void MagicUpdateMistA(void);
void MagicUpdateMistB(void);

#endif
