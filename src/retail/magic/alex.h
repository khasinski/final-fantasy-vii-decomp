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
    u8 pad00[0x8];
    s16 frame;
} AlexSpriteDesc;

extern AlexSubSlot g_MagicSubSlots200[200];
extern void (*g_MagicSubFuncs200[200])(void*);
extern AlexSpriteDesc g_MagicSmokeDesc;
extern AlexSpriteDesc g_MagicSmokeDesc2;
extern u8 g_MagicSmokeMaxFrame;
extern ModelRenderDesc g_MagicFlashModel;
extern s16 g_BattleEffectCount;
extern void* g_BattlePrim;

MATRIX* MagicSetBillboardAt(SVECTOR* pos, s32 scale, s32 zOffset);
AlexSubSlot* MagicSubAlloc200(void (*fn)(void*));
void MagicDrawAlexSmoke(SVECTOR* pos, s32 frame, s16 scale);

#endif
