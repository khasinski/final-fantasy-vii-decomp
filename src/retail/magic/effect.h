#ifndef RETAIL_MAGIC_EFFECT_H
#define RETAIL_MAGIC_EFFECT_H

#include <common.h>
#include <akao.h>
#include <battle/battle.h>
#include <magic/magic_private.h>
#include "effect_prims.h"

// Engine services and overlay buffers most effects use. Each unit still lays out its own
// g_BattleEffectSlots entry.
extern void* g_MagicPrimBuffer;
extern CVECTOR g_BattleStageFarColor;
extern s16 g_BattleDetachedCursor;
extern SVECTOR g_BattleCameraTarget;
extern u8 g_BattleStageHideFlags;
extern SVECTOR g_BattleCameraPos;
extern u8 g_BattleHitActor;
extern u8 g_BattleMenuLocked;
extern u8 g_BattleEffectOnlyAction;
extern u8 g_BattleTargetSlots[];
extern void* g_BattleStageFirstPart;
extern DB g_db[2];
extern u_long g_MagicTexture[]; // the pictures the effect loads into VRAM

// The entry of the task that runs, in the list for the effects or in the one that BattleDetachedRegister fills
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define CURRENT_DETACHED (&g_BattleDetachedSlots[g_BattleDetachedCursor])

// Place and turn of a model
#define MODEL_POS(index) (&g_BattleModels[index].rootTrans)
#define MODEL_ROTATION(index) (&g_BattleModels[index].rootRot)

// An entry of g_BattleEffectSlots for an effect that keeps only the two fields every effect has.
typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[14];
} EffectSlot;

// ... or these two and a place.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[10];
} EffectPosSlot;

// The largest collision radius of a target that an effect grows with, and the one for the narrower things (2/3).
#define MAX_TARGET_RADIUS 1900
#define MAX_TARGET_RADIUS_SMALL 1266

// Things that come at so many a frame, in 1/256 pieces. Of a rate that is not whole the fraction makes one more in
// some of the frames. The loop behind it starts a piece for each ONE_PIECE in the rate.
#define ONE_PIECE 0x100
#define WITH_FRACTION(rate, frame) ((((frame) * (rate)) & (ONE_PIECE - 1)) + (rate))
#define ADD_FRACTION(rate, frame) ((rate) += ((rate) * (frame)) & (ONE_PIECE - 1)) // the same for a variable

// For g_BattleStageHideFlags
#define STAGE_HIDE_SCENE 0x7 // the background, the ground and the other parts
#define STAGE_HIDE_GROUND 0x4
#define STAGE_HIDE_RAIN 0x8

// Bit 15 of SpriteRenderDesc.frameIndex: clutBias is added to the palette of each quad, else it is ignored.
#define SPRITE_CLUT_BIAS 0x8000

// For BattleAddDrawModePrim. What is added to a list first is drawn last: the mode for the prims is added after them,
// the one that is added before them restores what the next ones expect.
#define BLEND_ADD 0x20
#define BLEND_SUBTRACT 0x40

// A model that is drawn at once is described in the scratchpad, and many effects make a matrix there.
#define SCRATCH_MODEL ((ModelRenderDesc*)0x1F800000)
#define SCRATCH_MATRIX ((MATRIX*)0x1F800000)

#define SET_STAGE_FADE(level)                                                                                          \
    do {                                                                                                               \
        g_BattleStageFade = level;                                                                                     \
    } while (0)

// MagicStart, MagicCardResolve and the callbacks for each target always get (targets or target, caster), also where
// a function needs only one of them.
s32 BattleEffectRegister(void (*callback)(void));
s32 BattleDetachedRegister(void (*callback)(void));
void BattleFixedPointRampInit(s32 frames);
void BattleFixedPointRampReconfigure(s32 frames);
void BattleFixedPointRampUpdateInit(s32 level, s32 frames);
void BattlePlaySoundAtActor(); // called without a prototype
void BattleWaitCdrom(void);
void BattleComputeRelativeMatrix(MATRIX* view, MATRIX* m, MATRIX* out);
void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* m);
s32 BattleCountSetBits(s32 mask);
void BattleEnqueueLoadImage(RECT* rect, u_long* image);
MATRIX* BattleSetMatrixPosition(SVECTOR* pos, s32 depthBias, MATRIX* m);
void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);
void BattleAddDrawModePrim(u_long* ot, u16 tpage);
u_long* BattleAddScreenFlash(); // called without a prototype
void MagicFlipPage(void);
void MagicSelectPage(void);
void MagicDrawImpact(void);
void MagicDrawImpactExact(void);
s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);

#endif
