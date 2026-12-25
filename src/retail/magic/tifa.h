#ifndef RETAIL_MAGIC_TIFA_H
#define RETAIL_MAGIC_TIFA_H

#include "tifa_effect.h"
#include "geometry.h"
#include "attack_target.h"

// A trail has room for 48 points here, more than any of them uses. One effect takes three trails in a row: the middle
// and the two edges.
#define TRAIL_CAPACITY 48
#define TRAIL_COUNT 8
#include "trail.h"

// Points of a disc or a ring on the screen, at both ends of the current part.
typedef struct {
    s32 centerSxy;
    s32 curOuterSxy;
    s32 prevOuterSxy;
    u8 pad0C[0x8];
    s32 curInnerSxy;
    s32 prevInnerSxy;
} TifaFanWork;

// Colours of the discs of the sparks, behind the points that a disc uses.
typedef struct {
    u8 pad00[0x10];
    s32 center;
    s32 edge;
} TifaDiscColor;

typedef union {
    CVECTOR rgb;
    s32 word;
} TifaColor;

// Colour of a trail: from `color` at the oldest point to `far` at the newest. The other two are those at both ends of
// the current segment.
typedef struct {
    TifaColor far;
    TifaColor color;
    TifaColor cur;
    TifaColor prev;
} TifaTrailColor;

typedef struct {
    s16 active;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 red; // added to the colour of the middle
    s16 size;
} TifaSpark;

typedef struct {
    SVECTOR* vertices;
    s32* model;
    u_long* ot;
    s32 otShift;
    void* prim;
    s32 flags; // DRAW_*
    s32 tpageFlags; // the texture page of the faces in the upper half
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
    s32 sxy0; // of a trail: the left edge, the right edge and the middle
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

#define DRAW_BOTH_SIDES 1
// From `color` to the grey of the face, else from that grey to the far colour that is set. Nothing asks for it.
#define DRAW_FADE_TO_GREY 2

#define TIFA_CTX ((TifaDrawCtx*)0x1F800000)

#define TIFA_FILE 0x1A // TIFATIFA.LZS, the texture for the pillar of Final Heaven

// The memory of g_MagicTexture is used again when its picture is in the VRAM: room for TIFA_FILE, the sparks of a hit,
// a page of primitives for each display buffer.
#define TIFA_FILE_ROOM 0x9000
#define PRIM_PAGES 0x9960
#define PRIM_PAGE_SIZE 0xB000

// Parts of a full circle in the rings and discs of light, and in the discs of the sparks
#define CIRCLE_POINTS 32
#define SPARK_POINTS 8

// Bones of Tifa
#define TIFA_BODY 1
#define TIFA_STANDING_FOOT 16
#define TIFA_KICKING_FOOT 23
#define TIFA_OTHER_HAND 28
#define TIFA_HAND 32 // the one that strikes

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

// How far an effect with a fadeStart has faded, up to full.
#define FADE_PROGRESS(effect, full)                                                                                    \
    ((full) / ((effect)->duration - (effect)->fadeStart) * ((effect)->frame - (effect)->fadeStart))

// The level is the brightness, with MODEL_DEPTH_CUE how much of the far colour the model takes on.
#define SET_MODEL_DESC(data, renderFlags, level, page, palette)                                                        \
    SCRATCH_MODEL->model = data;                                                                                       \
    SCRATCH_MODEL->flags = renderFlags;                                                                                \
    SCRATCH_MODEL->uvOffset = 0;                                                                                       \
    SCRATCH_MODEL->color = level;                                                                                      \
    SCRATCH_MODEL->tpage = page;                                                                                       \
    SCRATCH_MODEL->clut = palette

extern s32 g_MagicTargetMask;
extern SVECTOR g_MagicCasterPos;
extern SVECTOR g_MagicTifaChargePos; // the charging fist, or where Tifa holds the target
extern SVECTOR g_MagicTargetHome; // where the target stood before the attack moves it
extern SVECTOR g_MagicTargetHead;
extern SVECTOR g_MagicTargetFeet;
extern u8* g_MagicPrimBase; // g_MagicTexture: the pages of primitives begin PRIM_PAGES behind it
extern s32 g_MagicFlashModel[];
extern MagicTrail g_MagicTrails[TRAIL_COUNT];
extern SVECTOR g_MagicTrailPoints[TRAIL_COUNT][TRAIL_CAPACITY];
extern s32 g_MagicNextTrail;
extern TifaSpark* g_MagicSparks; // behind the room for TIFA_FILE
extern SVECTOR g_MagicBurstPos; // where the rays of a hit start; the middle of the drops and flashes of Dolphin Blow
extern SVECTOR g_MagicCircleVerts[];
extern SVECTOR g_MagicOuterRing[];
extern SVECTOR g_MagicInnerRing[];

// The first writes to g_MagicCircleVerts.
void MagicBuildCircle(s32 count, s32 radius);
void MagicBuildCircleTo(s32 count, s32 radius, SVECTOR* out);
void MagicProjectTri(TifaDrawCtx* ctx, SVECTOR* v0, SVECTOR* v1, SVECTOR* v2);
void MagicAddBladeSegment(TifaDrawCtx* ctx, s32 step, s32 count);
void MagicAddRibbonSegment(TifaDrawCtx* ctx, s32 step, s32 count);
void MagicPushArc(MagicTrail* trail, SVECTOR* points, SVECTOR* to, SVECTOR* center, s32 angleStep);
void MagicPushArc2(MagicTrail* trail, SVECTOR* points, SVECTOR* to, SVECTOR* center, s32 angleStep);
void MagicSpawnFootSparkles(s32 kickingFoot);
// Both draw with the matrix that is set, a disc from g_MagicCircleVerts, a ring between the outer and the inner circle.
void MagicDrawDiscFan(TifaDrawCtx* ctx, s32 count, u32 centerColor, u32 edgeColor);
void MagicDrawRingQuad(TifaDrawCtx* ctx, s32 count, u32 outerColor, u32 innerColor);

// Effects that the attacks start
void MagicDrawHitBurstA(void);
void MagicDrawHitBurstB(void);
void MagicDrawFlash(void);
void MagicTifaFlashRing(void);
void MagicDrawShockwave(void);
void MagicTifaThrowTarget(void);

#endif
