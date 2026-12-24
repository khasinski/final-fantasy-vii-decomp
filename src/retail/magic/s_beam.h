#ifndef RETAIL_MAGIC_S_BEAM_H
#define RETAIL_MAGIC_S_BEAM_H

#include "effect.h"

// The slot of the rays, their impacts and what starts them.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot; // or the speed of a piece
    s16 target;
    s16 scale; // or the turn of a piece about X
    s16 depthBias; // or its turn about Y
    s16 pad1A[3];
} SBeamEffect;

extern SBeamEffect g_BattleEffectSlots[];
extern ModelRenderDesc g_MagicBeamModel;
extern ModelRenderDesc g_MagicCoreModel;
extern SVECTOR g_MagicCoreRot;
extern s32 g_MagicCoreMesh0[];
extern s32 g_MagicCoreMesh1[];
extern s32 g_MagicCoreMesh2[];
extern ModelRenderDesc g_MagicRingModel;
extern MATRIX g_MagicRingMat;
extern SpriteRenderDesc g_MagicDebrisDesc;
extern ModelRenderDesc g_MagicFlashModel;
extern MATRIX g_MagicFlashMat;
extern MATRIX* g_MagicFlashWork;
extern ModelRenderDesc g_MagicSubBeamModel;
extern SVECTOR g_MagicTargetCenter;
extern s32 g_MagicTargetMask;
extern s32 g_MagicBeamPitch;

void BattleMatrixOrthonormalize(MATRIX* m);
void MagicLockOnTargets(void);
void MagicDrawMainImpact(void);
void MagicDrawBeamFlash(void);
void MagicDrawSubBeam(void);
void MagicSpawnSubBeams(void);
void MagicSpawnTargetBeam(s32 index, s32 arg);
void MagicDrawMainBeam(void);
void MagicDrawBeamCore(void);
void MagicSpawnBeamRings(void);
void MagicDrawBeamDebris(void);
void MagicUpdateSBeam(void);

#endif
