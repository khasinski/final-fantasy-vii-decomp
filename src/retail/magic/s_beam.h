#ifndef RETAIL_MAGIC_S_BEAM_H
#define RETAIL_MAGIC_S_BEAM_H

#include "effect.h"

typedef struct {
    SpriteAnim* anim;
    CVECTOR color;
    u8 pad08[4];
} SBeamSpriteDesc;

extern void* g_MagicPrim;
extern ModelRenderDesc g_MagicBeamModel;
extern ModelRenderDesc g_MagicCoreModel;
extern SVECTOR g_MagicCoreRot;
extern u8 g_MagicCoreMesh0[];
extern u8 g_MagicCoreMesh1[];
extern u8 g_MagicCoreMesh2[];
extern ModelRenderDesc g_MagicRingModel;
extern MATRIX g_MagicRingMat;
extern SBeamSpriteDesc g_MagicDebrisDesc;
extern ModelRenderDesc g_MagicFlashModel;
extern MATRIX g_MagicFlashMat;
extern MATRIX* g_MagicFlashWork;
extern ModelRenderDesc g_MagicSubBeamModel;
extern SVECTOR g_MagicTargetCenter;
extern s32 g_MagicTargetMask;
extern s32 g_MagicBeamPitch;

extern void BattleMatrixOrthonormalize(MATRIX* m);
extern void MagicUpdateBeamHits(void);
extern void MagicDrawMainImpact(void);
extern void MagicDrawBeamFlash(void);
extern void MagicDrawSubBeam(void);
extern void MagicSpawnSubBeams(void);
extern void MagicSpawnTargetBeam(s32 index, s32 arg);

#endif
