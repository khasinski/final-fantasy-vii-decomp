#ifndef RETAIL_MAGIC_TIFA_ATTACK_H
#define RETAIL_MAGIC_TIFA_ATTACK_H

#include "tifa.h"

// Bones of Tifa
#define TIFA_BODY 1
#define TIFA_HIP 16
#define TIFA_FOOT 23
#define TIFA_HAND 32

#define SPARK_COUNT 100
#define SPARKS ((TifaSpark*)g_MagicTexEnd)

// What the updates of the attacks and the effects that they start keep in a slot.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 pad0E[3];
    s16 target;
    s16 pad16;
    s16 palette;
    s16 pad1A[3];
} TifaHitEffect;

// Draws a trail of three lines of points: two edges and the middle. The effect ends when no points are left.
typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[10];
    s16 trail; // the first of three
    s16 duration;
    s16 pad1C[2];
} TifaTrailEffect;

typedef struct {
    s16 active;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 red; // added to the colour
    s16 size;
} TifaSpark;

// How many sparks to throw out, and how fast.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 size;
    s16 speed;
    s16 spawnFrames;
    s16 spawnCount; // in one frame
    s16 pad14[2];
    s16 duration;
    s16 sparkDuration;
    s16 pad1C[2];
} TifaSparkEffect;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR direction; // pad: how far the ray turns when it follows its side
    SVECTOR side;
    s16 width;
    s16 widthStep;
    s16 length;
    s16 lengthStep;
    s16 duration;
    s16 follow;
} TifaRayEffect;

// A model or a picture that grows and fades.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 scaleVel;
    s16 rotY;
    s16 rotYVel;
    s16 target;
    s16 pad16;
    s16 duration;
    s16 fadeStart;
    s16 pad1C[2];
} TifaBlastEffect;
// A streak that flies into the charging fist.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 len;
    s16 lenStep;
    s16 speed;
    s16 green;
    s16 pad14[2];
    s16 prevDist;
    s16 lastDist;
    s16 pad1C[2];
} TifaChargeLineEffect;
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
} TifaRockEffect;
typedef union {
    TifaHitEffect hit;
    TifaSparkEffect sparks;
    TifaRayEffect ray;
    TifaTrailEffect trail;
    TifaBlastEffect blast;
    TifaChargeLineEffect line;
    TifaRockEffect rock;
} TifaEffect;

extern TifaEffect g_BattleEffectSlots[];

void MagicDrawHitBurstA(void);
void MagicDrawFlash(void);
void MagicDrawHitSparks(void);
void MagicDrawHitRay(void);
void MagicDrawSweepTrail(void);
void MagicDrawSomersaultTrail(void);
void MagicDrawWaterkickTrail(void);
void BattleSpawnPartFlickerEffect(s32 actor);

// Takes the next trail and empties it.
static inline void MagicNewTrail(s32 length) {
    s32 trail = g_MagicNextTrail;

    g_MagicTrails[trail].write = g_MagicTrails[trail].read = g_MagicTrails[trail].count = 0;
    g_MagicTrails[trail].length = length;
    if (++g_MagicNextTrail >= TRAIL_COUNT) {
        g_MagicNextTrail = 0;
    }
}

// Draws the trail from its oldest to its newest points.
static inline void MagicDrawTrail(TifaDrawCtx* ctx, MagicTrail* middle, MagicTrail* left, MagicTrail* right) {
    s32 i;
    s32 next;
    s32 step;
    s32 count;

    ctx->u.trail[0].far.word = 0x201010;
    ctx->u.trail[0].color = ctx->u.trail[0].cur = 0x60000;
    ctx->u.trail[1].far.word = 0x785858;
    ctx->u.trail[1].color = ctx->u.trail[1].cur = 0x280202;
    i = middle->read;
    count = middle->count - 1;
    MagicProjectTri(ctx, left->points[i], right->points[i], middle->points[i]);
    for (step = 1; step <= count; step++) {
        if (i >= middle->length) {
            i = 0;
        }
        next = i + 1;
        if (next >= middle->length) {
            next = 0;
        }
        ctx->prevSxy0 = ctx->sxy0;
        ctx->prevSxy1 = ctx->sxy1;
        ctx->prevSxy2 = ctx->sxy2;
        ctx->prevOtz = ctx->otz;
        ctx->u.trail[0].prev = ctx->u.trail[0].cur;
        ctx->u.trail[1].prev = ctx->u.trail[1].cur;
        MagicProjectTri(ctx, left->points[next], right->points[next], middle->points[next]);
        MagicAddBladeSegment(ctx, step, count);
        i++;
    }
}

// Takes the oldest points away.
static inline void MagicShortenTrail(MagicTrail* middle, MagicTrail* left, MagicTrail* right) {
    middle->read++;
    left->read++;
    right->read++;
    middle->count--;
    left->count--;
    right->count--;
    if (middle->read >= middle->length) {
        middle->read = left->read = right->read = 0;
    }
}

#endif
