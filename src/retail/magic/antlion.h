#ifndef RETAIL_MAGIC_ANTLION_H
#define RETAIL_MAGIC_ANTLION_H

#include "effect.h"

typedef struct {
    SVECTOR* v[4];
    POLY_GT4 bgPrims[2];
    POLY_GT4 drawPrims[4];
} AntlionPitQuad;

typedef struct {
    SVECTOR verts[17][16];
    AntlionPitQuad quads[16][16];
    CVECTOR colors[17];
} AntlionPitMesh;

typedef struct {
    SVECTOR rot;
    MATRIX mat;
    s32 otz;
    s32 p;
    s32 flag;
} AntlionSandWork;

extern s32 g_dbIndex;
extern DB g_db[2];
extern void* g_BattleStageFirstPart;
extern u8 g_BattleMenuLocked;
extern void* g_BattlePrim;

extern SVECTOR g_MagicPitRot;
extern MATRIX g_MagicPlace;
extern s32 g_MagicPitOffsetZ;
extern ModelRenderDesc g_MagicStageModel;
extern TILE g_MagicClearTile;
extern POLY_G4 g_MagicBgPoly;
extern AntlionPitMesh* g_MagicPitMesh;
extern SVECTOR g_MagicVortexRot0;
extern SVECTOR g_MagicVortexRot1;
extern CVECTOR g_MagicSandColor;
extern AntlionSandWork* g_MagicSandWork;
extern s32 g_MagicSandAccum;
extern DR_ENV g_MagicDrawEnv;
extern DR_AREA g_MagicDrawArea;
extern DR_OFFSET g_MagicDrawOffset;
extern u16 g_MagicDrawOffsetPos[2];
extern MATRIX g_MagicView;
extern s16 g_MagicTargetMask;
extern s32 g_MagicPitScale;
extern u8 g_MagicAnchorData[];
extern u8 g_MagicTimData[];

extern void* MagicDrawModelPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* prim);
extern s32 MagicEaseZero(s32 t, s32 mode);
extern void MagicInitPitAlloc(void);
extern void MagicInitPitMesh(void);
extern void MagicDeformPitMesh(s32 depth, s32 c0, s32 c1);
extern void MagicDrawPit(MATRIX* m);
extern void MagicDrawVortexLayer(MATRIX* m, s32 depth);
extern s32 MagicGetPitHeight(SVECTOR* pos);
extern void MagicUpdateSinkingModel(BattleModel* model, void* slot);
extern void MagicUpdatePit(void);
extern void MagicDrawPitEffect(void);
extern void MagicUpdateVortex(void);
extern void MagicSinkTarget(void);
extern void MagicSinkTargetAlt(void);
extern void MagicDrawSandParticle(void);
extern void MagicSpawnSandParticles(void);
extern void MagicRegisterTarget(s32 index);
extern void MagicTickAntlion(void);
extern void MagicInitAnchor(u8* data, MATRIX* mat, s32 arg);

#endif
