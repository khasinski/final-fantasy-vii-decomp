#ifndef RETAIL_MAGIC_TUPON_H
#define RETAIL_MAGIC_TUPON_H

#include "effect.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[12];
} MagicSubSlot28;

typedef struct {
    s16 state;
    s16 frame;
    s32 level;
    s32 pad08;
    s32 step;
    s32 pad10[4];
} TuponFadeEffect;

typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX mat;
} TuponDebrisWork;

typedef struct {
    u8 pad00[0x8];
    s16 frame;
} TuponSpriteDesc;

extern MagicSubSlot28 g_MagicSubSlots300[300];
extern void (*g_MagicSubFuncs300[300])(void*);
extern TuponFadeEffect* g_MagicFadeSlot;
extern TILE g_MagicFadeTiles[2];
extern s32 g_MagicFadeFlip;
extern ModelRenderDesc g_MagicFlareModel;
extern SVECTOR g_MagicOriginPos;
extern ModelRenderDesc g_MagicDebrisModel;
extern s32* g_MagicDebrisModels[];
extern TuponDebrisWork* g_MagicDebrisWork;
extern MATRIX g_MagicView;
extern MATRIX g_MagicGlobeMat;
extern MATRIX* g_MagicGlobeWork;
extern ModelRenderDesc g_MagicGlobeModel;
extern TuponSpriteDesc g_MagicSmokeDescA;
extern TuponSpriteDesc g_MagicSmokeDescB;
extern u8 g_MagicSmokeMaxFrame;
extern void* g_BattlePrim;

MATRIX* MagicSetBillboardAt(SVECTOR* pos, s32 scale, s32 zOffset);
void MagicUpdateTuponRock(void);

#endif
