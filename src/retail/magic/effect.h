#ifndef RETAIL_MAGIC_EFFECT_H
#define RETAIL_MAGIC_EFFECT_H

#include <common.h>
#include <akao.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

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

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

// What BattleEventQueuePush returns for BATTLE_EVENT_LOAD_FILE: a file of the effect is read while the effect runs.
typedef struct {
    s16 pad00[6];
    u_long* buffer;
    s16 file;
} LoadFileEvent;

#define SET_STAGE_FADE(level)                                                                                          \
    do {                                                                                                               \
        g_BattleStageFade = level;                                                                                     \
    } while (0)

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
