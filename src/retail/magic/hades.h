#ifndef RETAIL_MAGIC_HADES_H
#define RETAIL_MAGIC_HADES_H

#include "effect.h"

#define HADES_SCRATCHPAD 0x1F800000
#define HADES_RIBBON_POINTS 64
#define HADES_RIBBON_COUNT 32

// Scratchpad work area of the ribbons, the rings and the two gradient models.
typedef struct {
    s32* model;
    u_long* ot;
    s32 otShift;
    void* prim;
    u8 pad10[0xC];
    s32 otz;
    s32 prevOtz;
    u8 pad24[4];
    SVECTOR left;  // edges of a ribbon, from its middle
    SVECTOR right;
    SVECTOR pos;
    u8 pad40[8];
    SVECTOR radVec;
    SVECTOR rotOut;
    u8 pad58[0x10];
    s32 sxy[3];
    u8 pad74[0x14];
    s32 prevSxy[2];
    u8 pad90[0x18];
    s32 farColor; // colours are CVECTORs, copied as words
    s32 baseColor;
    s32 color;
    s32 prevColor;
    u8 padB8[0x10];
    SVECTOR rot;
    MATRIX mat;
} HadesDrawCtx;

// The last points a ribbon or a ring went through, as a queue that drops the oldest.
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
    s16 red; // the colour swings between red and blue; read as one word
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
    u8 pad02[0x16];
} HadesMistParticle;

// All particles; the memory held the texture until it was uploaded.
typedef struct {
    union {
        HadesMistParticle mist[1500];
        HadesFlowParticle flow[1500];
    } u;
    HadesSmokeParticle smoke[200];
    HadesBlastParticle blast[300];
} HadesParticles;

extern SVECTOR g_MagicCircleVerts[];
extern s32 g_MagicCircleSxy[];
extern s32 g_MagicPrevCircleSxy[];
extern HadesRingBuf g_MagicRingBufs[HADES_RIBBON_COUNT];
extern SVECTOR g_MagicRingPoints[HADES_RIBBON_COUNT][HADES_RIBBON_POINTS];
extern MATRIX g_MagicFogMat;
extern SVECTOR g_MagicStageRot; // vy: 0x800 when the targets are on the far side
extern MATRIX g_MagicStageMat;
extern MATRIX g_MagicWorldMat;
extern MATRIX g_MagicFogWorldMat;
extern MATRIX g_MagicPotMat;
extern MATRIX g_MagicCauldronMat;
extern MATRIX g_MagicCauldronWorldMat;
extern s32 g_MagicFogModel[];
extern s32 g_MagicCauldronModel[];
extern s32 g_MagicBoltFrames[4];
extern s32 g_MagicWaveFrames[2];
extern HadesParticles* g_MagicParticles;
extern u16 g_MagicPalettes[15][16]; // the smoke texture's colours, one place further each
extern s32 g_MagicFinished; // negative once the model of Hades is gone
extern void* g_BattlePrim;

static inline s32 FixedMul(s32 a, s32 b) {
    return (a * b) >> 12;
}

void* MagicDrawFogModel(HadesDrawCtx* ctx, s32 fade);
void* MagicDrawCauldronModel(HadesDrawCtx* ctx, s32 fade);
void MagicUpdateBolt(void);
void MagicUpdateWave(void);
void MagicUpdateMistA(void);
void MagicUpdateMistB(void);

void MagicProjectRingVerts(HadesDrawCtx* ctx, s32 count);
void MagicBuildCircleVerts(HadesDrawCtx* ctx, SVECTOR* center, s32 count, s32 radius);
void MagicRingBufPush(HadesRingBuf* ring, SVECTOR* point);

#endif
