#ifndef RETAIL_MAGIC_HADES_H
#define RETAIL_MAGIC_HADES_H

#include "effect.h"

typedef struct {
    s32* model;
    u_long* ot;
    s32 otShift;
    void* prim;
    u8 pad10[0xC];
    s16 otz;
    s16 pad1E;
    u8 pad20[0x28];
    SVECTOR radVec;
    SVECTOR rotOut;
    u8 pad58[0x70];
    SVECTOR rot;
    MATRIX mat;
} HadesDrawCtx;

typedef struct {
    s32 head;
    s32 tail;
    s32 count;
    s32 capacity;
    s32 lastHead;
    s32 entries[64];
} HadesRingBuf;

typedef struct {
    s16 active;
    u8 pad02[0x16];
} HadesMistParticle;

extern SVECTOR g_MagicCircleVerts[];
extern s32 g_MagicCircleSxy[];
extern HadesRingBuf g_MagicRingBufs[32];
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

void* MagicDrawFogModel(HadesDrawCtx* ctx, s32 fade);
void* MagicDrawCauldronModel(HadesDrawCtx* ctx, s32 fade);
void MagicUpdateBolt(void);
void MagicUpdateWave(void);
void MagicUpdateMistA(void);
void MagicUpdateMistB(void);

#endif
