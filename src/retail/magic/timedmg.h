#ifndef RETAIL_MAGIC_TIMEDMG_H
#define RETAIL_MAGIC_TIMEDMG_H

#include "effect.h"

typedef struct {
    SpriteAnim* anim;
    CVECTOR color;
    u8 pad08[4];
} TimeDmgSpriteDesc;

// One cell of the screen that ripples: the projected corners and a textured quad for each display buffer.
typedef struct {
    DVECTOR* corners[4];
    POLY_FT4 prims[2];
} TimeDmgCell;

// DR_MOVE with the coordinates of its three last words
typedef struct {
    u32 tag;
    u32 code[2];
    DVECTOR from;
    DVECTOR to;
    s16 w;
    s16 h;
} TimeDmgScreenCopy;

extern s32 g_MagicCopySize;
extern s32 g_MagicMargin;
extern TimeDmgCell g_MagicCells[16][16];
extern POLY_F3 g_MagicMask[2][16];
extern TimeDmgScreenCopy g_MagicScreenCopy[2];
extern MATRIX g_MagicGridMat;
extern TimeDmgSpriteDesc g_MagicHandDesc;
extern VECTOR g_MagicHandScale0;
extern VECTOR g_MagicHandScale1;
extern DVECTOR g_MagicGridPts[17][16]; // [ring][segment]
extern s32 g_MagicGridDepths[17][16];
extern DVECTOR g_MagicScreenPos;
extern u8 g_MagicPrimBuf[2][0x10000];
extern void* g_MagicPrim;
extern s32 g_MagicTargetMask;
extern u8 g_MagicTimData[];
extern s16 g_BattleActiveEffectCount;
extern u8 g_BattleStageFarR;
extern u8 g_BattleStageFarG;
extern u8 g_BattleStageFarB;

// Only the code is wanted: the game passes no rectangle and fills in the coordinates itself.
#define INIT_SCREEN_COPY(copy) ((void (*)())SetDrawMove)(copy)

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
