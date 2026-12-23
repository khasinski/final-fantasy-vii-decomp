#ifndef RETAIL_MAGIC_VAHAMUT0_H
#define RETAIL_MAGIC_VAHAMUT0_H

#include "effect.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0SubSlot;

typedef struct {
    s32 xy;
    u8 u;
    u8 pad05;
    u8 v;
    u8 pad07;
    s32 wh;
    u32 rgbCode;
    u16 tpage;
    u16 clut;
} MagicTileDesc;

extern Vahamut0SubSlot* g_MagicSubSlots;
extern void (*g_MagicSubFuncs[500])(void*);
extern SVECTOR* g_MagicMorphWork; // the four blended vertices of a face
extern MATRIX g_MagicView;
extern MATRIX g_MagicSkyMat;
extern MATRIX* g_MagicSkyWork;
extern VECTOR g_MagicSkyScale;
extern ModelRenderDesc g_MagicSkyModel;
extern SVECTOR g_MagicPlanetAPos;
extern ModelRenderDesc g_MagicPlanetAModel;
extern SVECTOR g_MagicPlanetBPos;
extern ModelRenderDesc g_MagicPlanetBModel;
extern s32 g_MagicPlanetStage;
extern SVECTOR g_MagicFlarePos;
extern ModelRenderDesc g_MagicFlareModel;
extern s32 g_MagicRingAccum;
extern SVECTOR g_MagicTriVerts[3];
extern s32 g_MagicSparkAngle;
extern TILE g_MagicBgTiles[2];
extern s32 g_MagicBgFlip;
extern s16 g_BattleEffectCount;
extern void* g_BattlePrim;

void* MagicAddMorphedPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, u8* deltas, s32 weight);
MATRIX* MagicSetBillboardAt(SVECTOR* pos, s32 scale, s32 zOffset);
s32 MagicEaseZero(s32 t, s32 weight);
void MagicDrawPlanetA(void);
void MagicDrawPlanetB(void);
void MagicDrawPlanetC(void);
void MagicUpdateBeam(void);
void MagicUpdateRing(void);
void MagicUpdateSpark(void);

#endif
