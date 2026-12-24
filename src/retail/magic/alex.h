#ifndef RETAIL_MAGIC_ALEX_H
#define RETAIL_MAGIC_ALEX_H

#include "effect.h"

typedef struct {
    s32 byteSize;
    SVECTOR verts[1];
} AlexVertBuf;

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    s16 scale;
    s16 pad16;
} AlexSubSlot;

typedef struct {
    s16 state; // EFFECT_DONE ends the effect; of a piece of the ground: its model, of a beam: the eye
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    union {
        s32 all;
        u8 axis[4]; // in 1/256 of a turn
    } spin;
    s16 scale;
    s16 rise;
    s16 colorTo; // place in the colours of the beam
    s16 colorFrom;
} AlexEffect;

// Scratchpad of a piece of the ground.
typedef struct {
    SVECTOR rotation;
    VECTOR scale;
    MATRIX matrix;
} AlexModelWork;

// Moves the renderer to a piece of the ground.
#define PLACE_PIECE(work)                                                                                              \
    (work)->rotation.vx = effect->spin.axis[0] * 16;                                                                   \
    (work)->rotation.vy = effect->spin.axis[1] * 16;                                                                   \
    (work)->rotation.vz = effect->spin.axis[2] * 16;                                                                   \
    RotMatrix(&(work)->rotation, &(work)->matrix);                                                                     \
    (work)->matrix.t[0] = effect->pos.vx;                                                                              \
    (work)->matrix.t[1] = effect->pos.vy;                                                                              \
    (work)->matrix.t[2] = effect->pos.vz;                                                                              \
    (work)->scale.vx = (work)->scale.vy = (work)->scale.vz = effect->scale;                                            \
    ScaleMatrix(&(work)->matrix, &(work)->scale);                                                                      \
    CompMatrix(&g_MagicView, &(work)->matrix, &(work)->matrix);                                                        \
    SetRotMatrix(&(work)->matrix);                                                                                     \
    SetTransMatrix(&(work)->matrix)

// Scratchpad of the pit: the corners of a face of its black cover.
typedef struct {
    SVECTOR corners[4];
    MATRIX matrix;
    long depthCue;
    long flag;
} AlexPitWork;

#define PIT_OT_BITS 8
#define PIT_POSES 10

#define ALEX_MODEL 3
#define ALEX_TARGET_Z 5000 // the middle of the targets in the scene
#define CRACK_COUNT 100
#define SUB_EFFECT_COUNT 200

extern AlexEffect g_BattleEffectSlots[];
extern SVECTOR g_BattleCameraPos;

extern MATRIX g_MagicView;
extern MATRIX g_MagicPlace; // turned to the targets, behind or before them
extern SVECTOR g_MagicPlaceAngle;
extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];
extern SVECTOR g_MagicCracks[CRACK_COUNT][3];

// The pit: the ground sinks from pose to pose. It has its own ordering table and lies behind everything.
extern AlexVertBuf g_MagicPitModel;
extern SVECTOR* g_MagicPitPoses[PIT_POSES];
extern SVECTOR g_MagicPitDeltas[];
extern ModelRenderDesc g_MagicPitModelDesc;
extern MATRIX g_MagicPitMatrix;
extern u_long* g_MagicPitOt[2][1 << PIT_OT_BITS];
extern s32 g_MagicPitPage;
extern POLY_F4 g_MagicPitCover[2][4];
extern AlexPitWork* g_MagicPitWork;

extern AlexSubSlot g_MagicSubSlots[SUB_EFFECT_COUNT];
extern void (*g_MagicSubFuncs[SUB_EFFECT_COUNT])();
extern SpriteRenderDesc g_MagicSmokeDesc;
extern SpriteRenderDesc g_MagicSmokeDesc2;
extern SpriteAnim g_MagicSmokeAnim;
extern ModelRenderDesc g_MagicDebrisModelDesc;
extern s32* g_MagicDebrisModels[3];
extern AlexModelWork* g_MagicDebrisWork;
extern s16 g_BattleEffectCount;

#define WHITEOUT_FRAMES 12
extern SpriteAnim* g_MagicWhiteoutFrames[WHITEOUT_FRAMES];

void MagicCalcMorphDeltas(AlexVertBuf* model, SVECTOR* target, SVECTOR* deltas);
void MagicApplyMorph(AlexVertBuf* model, SVECTOR* target, SVECTOR* deltas, s32 progress);
void* MagicAddHeightCuedPrims(ModelRenderDesc* desc, u_long** ot, s32 shift, void* prim);
void MagicDrawGroundWave(void);
MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s16 scale, s32 depthBias); // the scale is s32 in sprite.c
void MagicClearSubEffects(void);
AlexSubSlot* MagicNewSubEffect(void (*update)());
void MagicUpdateSubEffects(void);
void MagicDrawAlexSmoke(SVECTOR* pos, s32 frame, s16 scale);

// The effects in the order of the overlay.
void MagicShakeCamera(void);
void MagicDrawPit(void);
void MagicSpawnSwirlSmoke(void);
void MagicSpawnDebris(void);
s32 MagicSpawnFallingSmoke(void); // never sets its result
void MagicJoltCamera(void);
void MagicUpdateDampedSmoke(void);
s32 MagicSpawnMouthSmoke(void);
void MagicSweepBeam(void);
void MagicDrawBlastBall(void);
void MagicSpawnSpikes(void);
void MagicDrawPillar(void);
void MagicDrawWhiteout(void);
void MagicUpdateRubble(void);
void MagicDrawCracks(void);
void MagicRaiseAlexander(void);
void MagicUpdateAlexander(void);
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);

#endif
