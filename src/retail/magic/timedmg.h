#ifndef RETAIL_MAGIC_TIMEDMG_H
#define RETAIL_MAGIC_TIMEDMG_H

#include "effect.h"

// The slot of every part of the effect. The clock and the ripple only count frames.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 pad14[6];
} TimeDmgEffect;

typedef struct {
    SpriteAnim* anim;
    CVECTOR color;
    u8 pad08[4];
} TimeDmgSpriteDesc;

// The part of the screen that ripples is a disc.
#define RINGS 16
#define SEGMENTS 16
#define SEGMENT_ANGLE (0x1000 / SEGMENTS)

// The clock appears, runs and disappears.
#define CLOCK_OPEN_FRAMES 10
#define CLOCK_RUN_FRAMES 25
#define CLOCK_CLOSE_FRAMES 10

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

extern TimeDmgEffect g_BattleEffectSlots[];
extern s32 g_MagicCopySize;
extern s32 g_MagicMargin;
extern TimeDmgCell g_MagicCells[RINGS][SEGMENTS];
extern POLY_F3 g_MagicMask[2][SEGMENTS];
extern TimeDmgScreenCopy g_MagicScreenCopy[2];
extern MATRIX g_MagicGridMat;
extern TimeDmgSpriteDesc g_MagicHandDesc;
extern VECTOR g_MagicHandScale0;
extern VECTOR g_MagicHandScale1;
extern DVECTOR g_MagicGridPts[RINGS + 1][SEGMENTS];
extern s32 g_MagicGridDepths[RINGS + 1][SEGMENTS];
extern DVECTOR g_MagicScreenPos;
extern u8 g_MagicPrimBuf[2][0x10000];
extern void* g_MagicPrim;
extern s32 g_MagicTargetMask;
extern u8 g_MagicTimData[];

// Only the code is wanted: the game passes no rectangle and fills in the coordinates itself.
#define INIT_SCREEN_COPY(copy) ((void (*)())SetDrawMove)(copy)

void MagicProjectClamped(SVECTOR* pos, DVECTOR* out);
void MagicDrawRippleMesh(s32 x, s32 y);
void MagicUpdateRippleGrid(s32 depthScale, s32 phase, s32 amp);
void MagicInitRippleMesh(void);
void MagicUpdateRipple(void);
void MagicDrawClockRing(void);
void MagicDrawClockHands(void);
void MagicUpdateTimeDmg(void);
void MagicFlipTimeDmgPage(void);

#endif
