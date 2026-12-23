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

#define TIFA_CTX ((TifaDrawCtx*)0x1F800000)

// Bones of Tifa
#define TIFA_BODY 1
#define TIFA_STANDING_FOOT 16
#define TIFA_KICKING_FOOT 23
#define TIFA_HAND 32

// What the updates of the attacks and the pictures that they start keep in a slot.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 pad0E[3];
    s16 target;
    s16 pad16;
    s16 palette;
    s16 duration;
    s16 pad1C[2];
} TifaHitEffect;

// A model or a picture that grows and fades.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 scaleVel;
    s16 rotY;
    s16 rotYVel; // of a shockwave: how slowly it stops
    s16 target;
    s16 clut;
    s16 duration;
    s16 fadeStart;
    s16 pad1C[2];
} TifaBlastEffect;

// A rock of the meteor strike and the water of the dolphin blow.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 velX;
    s16 velY;
    s16 velZ;
    s16 accelY;
    s16 scale;
    s16 pad16;
    s16 rotX;
    s16 rotXVel;
    s16 duration;
    s16 fadeStart;
} TifaRockEffect;

// A puff that shoots up from the ground.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C;
    s16 velY;
    s16 pad10;
    s16 accelY;
    s16 spriteScale;
    s16 pad16[3];
    s16 endFrame;
    s16 delay;
} TifaRiseSparkEffect;

// A rock that is thrown up and falls.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos; // pad: the angle of the shadow
    s16 rotX;
    s16 velY;
    s16 rotZ;
    s16 accelY;
    s16 scale;
    s16 rotXVel;
    s16 model;
    s16 rotZVel;
    s16 duration;
    s16 fadeStart;
} TifaDebrisEffect;

// How far an effect with a fadeStart has faded, up to full.
#define FADE_PROGRESS(effect, full)                                                                                    \
    ((full) / ((effect)->duration - (effect)->fadeStart) * ((effect)->frame - (effect)->fadeStart))

#define SET_MODEL_DESC(prims, renderFlags, depth, page, palette)                                                       \
    SCRATCH_MODEL->model = prims;                                                                                      \
    SCRATCH_MODEL->flags = renderFlags;                                                                                \
    SCRATCH_MODEL->uvOffset = 0;                                                                                       \
    SCRATCH_MODEL->color = depth;                                                                                      \
    SCRATCH_MODEL->tpage = page;                                                                                       \
    SCRATCH_MODEL->clut = palette

extern s32 g_MagicCaster;
extern s32 g_MagicTargetMask;
extern SVECTOR g_MagicCasterPos;
extern SVECTOR g_MagicTifaChargePos; // the fist
extern SVECTOR g_MagicTargetHome;
extern SVECTOR g_MagicTargetHead;
extern SVECTOR g_MagicTargetFeet;
extern u_long g_MagicTexture[];
extern u8* g_MagicPrimBase; // the pages of primitives lie behind the textures
extern s32* g_MagicFlipSlot;
extern s32 g_MagicFlashModel[];
extern u8 g_BattleMenuLocked;
extern u16 g_BattleSennkokuTargetMask;
extern u16 g_BattleSennkokuCandidateMask;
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
void MagicBuildCircle(s32 count, s32 radius);
void MagicBuildCircleTo(s32 count, s32 radius, SVECTOR* out);
void MagicProjectTri(TifaDrawCtx* ctx, SVECTOR* v0, SVECTOR* v1, SVECTOR* v2);
void MagicAddBladeSegment(TifaDrawCtx* ctx, s32 step, s32 count);
void MagicAddRibbonSegment(TifaDrawCtx* ctx, s32 step, s32 count);
void MagicPushArc(MagicTrail* trail, SVECTOR* points, SVECTOR* to, SVECTOR* center, s32 angleStep);
void MagicPushArc2(MagicTrail* trail, SVECTOR* points, SVECTOR* to, SVECTOR* center, s32 angleStep);
void BattleSpawnPartFlickerEffect(s32 actor);
void MagicSpawnFootSparkles(s32 kickingFoot);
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
