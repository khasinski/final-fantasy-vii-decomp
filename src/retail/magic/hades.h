#ifndef RETAIL_MAGIC_HADES_H
#define RETAIL_MAGIC_HADES_H

#include "effect.h"

#define HADES_SCRATCHPAD 0x1F800000
#define HADES_RIBBON_POINTS 64
#define HADES_RIBBON_COUNT 32
#define HADES_PUFF_POOLS 5
#define HADES_PUFF_COUNT 300
#define FIRE_COUNT 4
#define PILLAR_COUNT 4
#define FLOW_POINT_COUNT 20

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
    s32 prevOtz;
    s32 flag;
    SVECTOR v[4]; // of the face, or offsets of the edges of a ribbon
    SVECTOR edge[4];
    s32 sxy[3];
    u8 pad74[0x14];
    s32 prevSxy[3];
    u8 pad94[0x14];
    s32 farColor;
    s32 color;
    s32 shaded;
    s32 prevShaded;
    s32 farColor2;
    s32 color2;
    s32 shaded2;
    s32 prevShaded2;
    SVECTOR rot;
    MATRIX mat;
    u8 padF0[0x20];
    VECTOR ray0;
    VECTOR ray1;
    HadesUv uv[4];
} HadesDrawCtx;

#define SCRATCHPAD ((HadesDrawCtx*)HADES_SCRATCHPAD)

// The latest points of something that moves, oldest at the tail.
typedef struct {
    s32 head;
    s32 tail;
    s32 count;
    s32 capacity;
    s32 lastHead;
    SVECTOR* entries[HADES_RIBBON_POINTS];
} HadesRingBuf;

typedef struct {
    s16 active;
    s16 frame;
    s16 x;
    s16 y;
    s16 z;
    s16 shrink;
    s16 vx;
    s16 vy;
    s16 vz;
    s16 gravity;
    s16 color;
    s16 scale;
} HadesSmokeParticle;

// A spark that the nearest two points of the flow field carry along.
typedef struct {
    s16 frame; // 0: free
    s16 lifetime;
    s16 x;
    s16 y;
    s16 z;
    s16 pad0A;
    s16 red; // the colour swings between red and blue; both are read as one word
    s16 blue;
    s16 colorStep;
    s16 toBlue;
    s16 inertia;
    s16 scale;
} HadesFlowParticle;

typedef struct {
    s16 active;
    s16 frame;
    s16 x;
    s16 y;
    s16 z;
    s16 growth;
    s16 vx;
    s16 vy;
    s16 vz;
    s16 lift;
    s16 red; // as in HadesFlowParticle
    s16 blue;
    s16 colorStep;
    s16 toBlue;
    s16 pad1C;
    s16 scale;
} HadesBlastParticle;

typedef struct {
    s16 active;
    s16 frame;
    s16 x;
    s16 y;
    s16 z;
    s16 pad0A;
    s16 vx;
    s16 pad0E;
    s16 vz;
    s16 pad12[2];
    s16 scale;
} HadesMistParticle;

// All particles; the memory held the texture until it was uploaded.
typedef struct {
    union {
        HadesMistParticle mist[1500];
        HadesMistParticle puffs[HADES_PUFF_POOLS][HADES_PUFF_COUNT]; // one pool for each source of dust
        HadesFlowParticle flow[1500];
    } u;
    HadesSmokeParticle smoke[200];
    HadesBlastParticle blast[300];
} HadesParticles;

// A point that carries the sparks along
typedef struct {
    SVECTOR pos;
    SVECTOR velocity;
} HadesFlowPoint;

extern SVECTOR g_MagicCircleVerts[]; // pad: the depth on the screen
extern s32 g_MagicCircleSxy[];
extern s32 g_MagicPrevCircleSxy[];
extern HadesRingBuf g_MagicRingBufs[HADES_RIBBON_COUNT];
extern SVECTOR g_MagicRingPoints[HADES_RIBBON_COUNT][HADES_RIBBON_POINTS];
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern s32 g_MagicRibbonCount;
extern MATRIX g_MagicFogMat;
extern SVECTOR g_MagicStageRot; // vy: 0x800 when the targets are on the far side
extern MATRIX g_MagicStageMat;
extern MATRIX g_MagicWorldMat;
extern MATRIX g_MagicFogWorldMat;
extern MATRIX g_MagicPotMat;
extern MATRIX g_MagicCauldronMat;
extern MATRIX g_MagicCauldronWorldMat;
extern s32 g_MagicFogModel[];
extern s32 g_MagicPillarModel[];
extern s32 g_MagicFireStarts[FIRE_COUNT];
extern s32 g_MagicFireAngles[FIRE_COUNT];
extern s32 g_MagicFireFrames[FIRE_COUNT];
extern s32 g_MagicIngredientX[FIRE_COUNT];
extern s32 g_MagicIngredientZ[FIRE_COUNT];
extern s32 g_MagicPillarWidths[PILLAR_COUNT];
extern s32 g_MagicPillarHeights[PILLAR_COUNT];
extern s32 g_MagicPillarAngles[PILLAR_COUNT];
extern s32 g_MagicPillarRiseFrames[PILLAR_COUNT];
extern s32 g_MagicPillarX[PILLAR_COUNT];
extern s32 g_MagicPillarZ[PILLAR_COUNT];
extern s32 g_MagicPillarStarts[PILLAR_COUNT];
extern s32 g_MagicPillarDepths[PILLAR_COUNT];
extern HadesFlowPoint g_MagicFlowPoints[FLOW_POINT_COUNT];
extern s32 g_MagicWaveFrames[2];
extern HadesParticles* g_MagicParticles;
extern u16 g_MagicPalettes[15][16]; // of the smoke texture, the colours one place further in each
extern s32 g_MagicFogRadius;
extern s32 g_MagicFinished; // negative once the model of Hades is gone
extern void* g_BattlePrim;

void MagicAddWaveSegment(HadesDrawCtx* ctx, s32 step, s32 count);
void MagicAddTubeSegment(HadesDrawCtx* ctx, s32 step, s32 count, s32 sides);
void MagicAddCrestSegment(HadesDrawCtx* ctx, s32 step, s32 count);
void MagicAddRibbonSegment(HadesDrawCtx* ctx, s32 step, s32 count);
void MagicProjectTri(HadesDrawCtx* ctx, SVECTOR* v0, SVECTOR* v1, SVECTOR* v2);
void MagicPushTrailPoint(HadesRingBuf* trail, SVECTOR* point);
void MagicProjectRingVerts(HadesDrawCtx* ctx, s32 count);
void MagicBuildCircleVerts(HadesDrawCtx* ctx, SVECTOR* center, s32 count, s32 radius);
void* MagicDrawFogModel(HadesDrawCtx* ctx, s32 fade);
void* MagicDrawPillarModel(HadesDrawCtx* ctx, s32 fade);
void MagicUpdateFire(void);
void MagicUpdateWave(void);
void MagicUpdateFog(void);
void MagicUpdatePillar(void);
void MagicUpdateIngredient(void);
void MagicUpdatePuffs(void);
void MagicUpdatePillarPuffs(void);

#endif
