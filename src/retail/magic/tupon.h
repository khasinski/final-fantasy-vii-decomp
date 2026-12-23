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

typedef struct {
    VECTOR scale;
    MATRIX mat;
} TuponWhirlWork;

// Applies the sine ease-in `count` times to a 0..0x1000 progress value.
static inline s32 TuponEase(s32 t, s32 count) {
    s32 i;

    for (i = 0; i < count; i++) {
        t = rsin(t / 4);
    }
    return t;
}

// The same curve mirrored: an ease-out.
static inline s32 TuponEaseOut(s32 t, s32 count) {
    s32 i;

    t = 0x1000 - t;
    for (i = 0; i < count; i++) {
        t = rsin(t / 4);
    }
    t = 0x1000 - t;
    return t;
}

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
extern CVECTOR g_MagicFarColors[];
extern ModelRenderDesc g_MagicDustModel;
extern TuponDebrisWork* g_MagicDustWork;
extern ModelRenderDesc g_MagicWhirlModel;
extern TuponWhirlWork* g_MagicWhirlWork;
extern u16* g_MagicRockFrames[];
extern SpriteRenderDesc g_MagicRockSprite;
extern SVECTOR* g_MagicRockPos;
extern TuponSpriteDesc g_MagicSmokeDescA;
extern TuponSpriteDesc g_MagicSmokeDescB;
extern u8 g_MagicSmokeMaxFrame;
extern void* g_BattlePrim;

MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);

#endif
