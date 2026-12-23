#ifndef RETAIL_MAGIC_TIFA_H
#define RETAIL_MAGIC_TIFA_H

#include "effect.h"

// A trail keeps 48 points here. One attack uses up to three trails in a row, one for each edge.
#define TRAIL_CAPACITY 48
#define TRAIL_COUNT 8
#include "trail.h"

typedef struct {
    s32 centerSxy;
    s32 curOuterSxy;
    s32 prevOuterSxy;
    u8 pad0C[0x8];
    s32 curInnerSxy;
    s32 prevInnerSxy;
} TifaFanWork;

// Colours of a disc in the place of the inner ring, which it does not have.
typedef struct {
    u8 pad00[0x10];
    s32 center;
    s32 edge;
} TifaDiscColor;

// Colour of a trail at both ends of the current segment.
typedef struct {
    union {
        CVECTOR rgb;
        s32 word;
    } far;
    s32 color;
    s32 cur;
    s32 prev;
} TifaTrailColor;

typedef struct {
    u8* vertices;
    s32* model;
    u_long* ot;
    s32 otShift;
    void* prim;
    s32 flags;
    s32 tpageFlags;
    s32 opz;
    s32 pad20;
    s32 otz;
    s32 prevOtz;
    s32 flag;
    u32 color;
    SVECTOR center; // also a point relative to a bone
    SVECTOR point;
    SVECTOR outer;
    SVECTOR origin; // also the fourth corner of a quad
    u8 pad54[0x20];
    s32 sxy0;
    s32 sxy1;
    s32 sxy2;
    u8 pad80[0x14];
    s32 prevSxy0;
    s32 prevSxy1;
    s32 prevSxy2;
    u8 padA0[0x14];
    union {
        TifaFanWork fan;
        TifaDiscColor disc;
        TifaTrailColor trail[2]; // of the edges and of the middle
    } u;
    u8 padD4[0x48];
    VECTOR direction;
} TifaDrawCtx;

// Standard PsyQ inline_c.h GTE far-color macro (RFC/GFC/BFC), not yet in include/psxsdk/inline_c.h.
#define gte_SetFarColor(r0, r1, r2)                                                                                    \
    __asm__ volatile("sll $12, %0, 4;"                                                                                 \
                     "sll $13, %1, 4;"                                                                                 \
                     "sll $14, %2, 4;"                                                                                 \
                     "ctc2 $12, $21;"                                                                                  \
                     "ctc2 $13, $22;"                                                                                  \
                     "ctc2 $14, $23"                                                                                   \
                     :                                                                                                 \
                     : "r"(r0), "r"(r1), "r"(r2)                                                                       \
                     : "$12", "$13", "$14")

// Reads the textures again.
typedef struct {
    u8 pad00[0xC];
    void* data;
    s16 mode;
} TifaVramEvent;

#define TIFA_CTX ((TifaDrawCtx*)0x1F800000)

extern s32 g_MagicCaster;
extern MagicTrail g_MagicTrails[TRAIL_COUNT];
extern SVECTOR g_MagicTrailPoints[TRAIL_COUNT][TRAIL_CAPACITY];
extern s32 g_MagicNextTrail;
extern u_long* g_MagicTexEnd; // free memory behind the textures
extern SVECTOR g_MagicBurstPos; // where the rays of a hit start
extern SVECTOR g_MagicCircleVerts[];
extern SVECTOR g_MagicOuterRing[];
extern SVECTOR g_MagicInnerRing[];

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);
void MagicTransformPoint(MATRIX* mat, SVECTOR* in, SVECTOR* out);
void MagicProjectTri(TifaDrawCtx* ctx, SVECTOR* v0, SVECTOR* v1, SVECTOR* v2);
void MagicAddBladeSegment(TifaDrawCtx* ctx, s32 step, s32 count);
void MagicAddRibbonSegment(TifaDrawCtx* ctx, s32 step, s32 count);
void MagicPushArc(MagicTrail* trail, SVECTOR* points, SVECTOR* to, SVECTOR* center, s32 angleStep);
void MagicPushArc2(MagicTrail* trail, SVECTOR* points, SVECTOR* to, SVECTOR* center, s32 angleStep);
void BattleSpawnPartFlickerEffect(s32 actor);
void MagicSpawnHandSparkles(s32 rightHand);
void MagicDrawDiscFan(TifaDrawCtx* ctx, s32 count, u32 centerColor, u32 edgeColor);
void MagicDrawRingQuad(TifaDrawCtx* ctx, s32 count, u32 outerColor, u32 innerColor);

// Effects that the attacks start
void MagicDrawHitBurstA(void);
void MagicDrawHitBurstB(void);
void MagicDrawFlash(void);
void MagicTifaFlashOrb(void);
void MagicDrawShockwave(void);
void MagicDrawMeteorRock(void);
void MagicDrawDomeExpand(void);
void MagicDrawRingExpand(void);
void MagicDrawRiseSpark(void);
void MagicTifaThrowTarget(void);

#endif
