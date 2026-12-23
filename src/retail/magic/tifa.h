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

#define TIFA_FILE 0x1A // with the textures

// The memory from g_MagicTexture on: textures, the sparks of a hit, a page of primitives for each picture.
#define TEXTURE_SIZE 0x9000
#define PRIM_PAGES 0x9960
#define PRIM_PAGE_SIZE 0xB000

// Parts of a full circle in the rings and discs of light, and in the discs of the sparks
#define CIRCLE_POINTS 32
#define SPARK_POINTS 8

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

// Sets the turn, the place and the size of a model.
#define PLACE_MODEL(rot, mat, scale, place, size)                                                                      \
    RotMatrix(&rot, &mat);                                                                                             \
    mat.t[0] = place.vx;                                                                                               \
    mat.t[1] = place.vy;                                                                                               \
    mat.t[2] = place.vz;                                                                                               \
    scale.vx = scale.vy = scale.vz = size;                                                                             \
    ScaleMatrix(&mat, &scale);                                                                                         \
    CompMatrix(&g_BattleWorldView.m, &mat, &mat);                                                                      \
    SetRotMatrix(&mat);                                                                                                \
    SetTransMatrix(&mat)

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
// The point "in" of a bone, whose matrix leads to the screen, in the battle scene.
void MagicTransformPoint(MATRIX* mat, SVECTOR* in, SVECTOR* out);
// The first goes to g_MagicCircleVerts.
void MagicBuildCircle(s32 count, s32 radius);
void MagicBuildCircleTo(s32 count, s32 radius, SVECTOR* out);
void MagicProjectTri(TifaDrawCtx* ctx, SVECTOR* v0, SVECTOR* v1, SVECTOR* v2);
void MagicAddBladeSegment(TifaDrawCtx* ctx, s32 step, s32 count);
void MagicAddRibbonSegment(TifaDrawCtx* ctx, s32 step, s32 count);
void MagicPushArc(MagicTrail* trail, SVECTOR* points, SVECTOR* to, SVECTOR* center, s32 angleStep);
void MagicPushArc2(MagicTrail* trail, SVECTOR* points, SVECTOR* to, SVECTOR* center, s32 angleStep);
void BattleSpawnPartFlickerEffect(s32 actor);
void MagicSpawnFootSparkles(s32 kickingFoot);
// Both draw with the matrix that is set, a disc from g_MagicCircleVerts, a ring between the outer and the inner circle.
void MagicDrawDiscFan(TifaDrawCtx* ctx, s32 count, u32 centerColor, u32 edgeColor);
void MagicDrawRingQuad(TifaDrawCtx* ctx, s32 count, u32 outerColor, u32 innerColor);

// Effects that the attacks start
void MagicDrawHitBurstA(void);
void MagicDrawHitBurstB(void);
void MagicDrawFlash(void);
void MagicTifaFlashOrb(void);
void MagicDrawShockwave(void);
void MagicTifaThrowTarget(void);

#endif
