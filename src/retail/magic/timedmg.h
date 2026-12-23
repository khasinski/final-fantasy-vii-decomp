#ifndef RETAIL_MAGIC_TIMEDMG_H
#define RETAIL_MAGIC_TIMEDMG_H

#include "effect.h"

typedef struct {
    SpriteAnim* anim;
    CVECTOR color;
    u8 pad08[4];
} TimeDmgSpriteDesc;

extern s32 g_MagicMargin;
extern MATRIX g_MagicGridMat;
extern TimeDmgSpriteDesc g_MagicHandDesc;
extern VECTOR g_MagicHandScale0;
extern VECTOR g_MagicHandScale1;
extern DVECTOR g_MagicGridPts[16][16];
extern s32 g_MagicGridDepths[16][16];
extern DVECTOR g_MagicScreenPos;
extern u8 g_MagicPrimBuf[2][0x10000];
extern void* g_MagicPrim;
extern s32 g_MagicTargetMask;
extern u8 g_MagicTimData[];
extern s16 g_BattleActiveEffectCount;
extern u8 g_BattleStageFarR;
extern u8 g_BattleStageFarG;
extern u8 g_BattleStageFarB;

extern void MagicProjectClamped(SVECTOR* pos, DVECTOR* out);
extern void MagicDrawRippleMesh(s32 x, s32 y);
extern void MagicUpdateRippleGrid(s32 depthScale, s32 phase, s32 amp);
extern void MagicInitRippleMesh(void);
extern void MagicTickRipple(void);
extern void MagicDrawClockRing(void);
extern void MagicDrawClockHands(void);
extern void MagicTickTimeDmg(void);
extern void MagicFlipTimeDmgPage(void);

#endif
