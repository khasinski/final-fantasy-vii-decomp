//! PSYQ=3.3 CC1=2.6.3
#include "tornado.h"

// Whether a spark this far from the camera is drawn; whirl draws them all.
#ifdef TORNADO_WHIRL
#define SPARK_VISIBLE(depth) 1
#else
#define SPARK_VISIBLE(depth) ((depth) > 0 && (depth) < 30000)
#endif

// Scratchpad work area
#define TRAIL_POINT ((SVECTOR*)0x1F800000)
#define TRAIL_ANGLES ((SVECTOR*)0x1F800008)

MagicTrail* MagicNewSpark(void) {
    s32 i;

    for (i = 0; i < TRAIL_COUNT; i++) {
        if (g_MagicSparks[i].state == EFFECT_DONE) {
            g_MagicSparks[i].state = 0;
            g_MagicSparks[i].frame = 0;
            g_MagicSparks[i].head = 0;
            return &g_MagicSparks[i];
        }
    }
    return NULL;
}

// One step along the spiral, which sinks and gets narrower until it reaches the bottom.
// A plain block: do {} while (0) would be a loop to the compiler, which then orders the registers differently.
#define ADVANCE_TRAIL(trail, point, angles, rotation)                                                                  \
    {                                                                                                                  \
        s32 height;                                                                                                    \
        s32 last;                                                                                                      \
        s16 radius;                                                                                                    \
                                                                                                                       \
        trail->angle += 0x25000 / trail->radius;                                                                       \
        height = trail->height -= 15000 / (trail->radius - 300);                                                       \
        last = trail->radius;                                                                                          \
        radius = height >> 3 >= -109 ? last - 100 - (height >> 4) : last + 10;                                         \
        trail->radius = radius;                                                                                        \
        if (trail->radius < 400) {                                                                                     \
            trail->radius = 400;                                                                                       \
        }                                                                                                              \
        point->vx = trail->radius;                                                                                     \
        point->vy = trail->height;                                                                                     \
        point->vz = 0;                                                                                                 \
        angles->vx = 0;                                                                                                \
        angles->vz = 0;                                                                                                \
        angles->vy = trail->angle;                                                                                     \
        RotMatrixYXZ(angles, rotation);                                                                                \
        ApplyMatrixSV(rotation, point, point);                                                                         \
        trail->points[trail->head].vx = point->vx + g_MagicCenter.vx;                                                  \
        trail->points[trail->head].vy = point->vy;                                                                     \
        trail->points[trail->head].vz = point->vz + g_MagicCenter.vz;                                                  \
        trail->head = (trail->head + 1) & (TRAIL_POINTS - 1);                                                          \
    }

// Three steps along the spiral, then a sprite on each of the last positions.
void MagicDrawSpark(MagicTrail* trail) {
    SVECTOR* point = TRAIL_POINT;
    SVECTOR* angles = TRAIL_ANGLES;
    MATRIX* rotation = (MATRIX*)0x1F800010;
    s32 i;
    s32 count;
    s32 index;
    s32 depth;

    if (!g_BattlePaused) {
        for (i = 0; i < 3; i++) {
            ADVANCE_TRAIL(trail, point, angles, rotation);
        }
    }
    count = trail->frame;
    if (count > 5) {
        count = 5;
    }
    index = (trail->head - count) & (TRAIL_POINTS - 1);
    for (i = 1; i < count; i++) {
        depth = BattleSetBillboardMatrix(&trail->points[index], 0x1000, 0)->t[2];
        if (SPARK_VISIBLE(depth)) {
            g_MagicSparkSprite.r = g_MagicSparkSprite.g = g_MagicSparkSprite.b =
                (u32)(i * 128 / 5 * g_MagicLevel) >> 12;
            g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicSparkSprite, g_cDb->ot, 12, g_MagicPrimBuffer);
        }
        index = (index + 1) & (TRAIL_POINTS - 1);
    }
    if (!g_BattlePaused) {
        if (++trail->frame > 50) {
            trail->state = EFFECT_DONE;
        }
    }
}

// The same spiral, drawn as a ribbon that gets brighter towards its head.
void MagicDrawRibbon(MagicTrail* trail) {
#ifdef TORNADO_WHIRL
    s32 color = 0x3A000000;
#endif
    SVECTOR* point = TRAIL_POINT;
    SVECTOR* angles = TRAIL_ANGLES;
    SVECTOR* v0 = (SVECTOR*)0x1F800010;
    SVECTOR* v1 = (SVECTOR*)0x1F800018;
    SVECTOR* v2 = (SVECTOR*)0x1F800020;
    SVECTOR* v3 = (SVECTOR*)0x1F800028;
    MATRIX* rotation = (MATRIX*)0x1F800030;
#ifndef TORNADO_WHIRL
    s32 color = 0x3A000000;
#endif
    POLY_G4* prim;
    s32 p;
    s32 flag;
    s32 otz;
    s32 level;
    s32 next;
    s32 i;
    s32 count;
    s32 index;

    if (!g_BattlePaused) {
        for (i = 0; i < 3; i++) {
            ADVANCE_TRAIL(trail, point, angles, rotation);
        }
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    count = trail->frame;
    if (count > TRAIL_POINTS) {
        count = TRAIL_POINTS;
    }
    index = (trail->head - count) & (TRAIL_POINTS - 1);
    for (i = 1; i < count; i++) {
        v0->vx = v1->vx = trail->points[index].vx;
        v0->vy = trail->points[index].vy - 25;
        v1->vy = trail->points[index].vy + 25;
        v0->vz = v1->vz = trail->points[index].vz;
        next = (index + 1) & (TRAIL_POINTS - 1);
        v2->vx = v3->vx = trail->points[next].vx;
        v2->vy = trail->points[next].vy - 25;
        v3->vy = trail->points[next].vy + 25;
        v2->vz = v3->vz = trail->points[next].vz;
        prim = g_MagicPrimBuffer;
        otz = RotAverage4(v0, v1, v2, v3, (s32*)&prim->x0, (s32*)&prim->x1, (s32*)&prim->x2, (s32*)&prim->x3, &p,
                          &flag);
        if (!(flag & 0x60000)) {
            prim->tag = 8 << 24;
            *(u32*)&prim->r0 = *(u32*)&prim->r1 = color;
            if (i == count - 1) {
                color = 0x3A000000;
            } else {
                level = (g_MagicLevel * 16) >> 12;
                color += (level << 16) | (level << 8) | level;
            }
            *(u32*)&prim->r2 = *(u32*)&prim->r3 = color;
            AddPrim(&g_cDb->ot[otz >> 2], prim);
            g_MagicPrimBuffer = prim + 1;
        }
        index = next;
    }
    if (!g_BattlePaused) {
        if (++trail->frame > 50) {
            trail->state = EFFECT_DONE;
        }
    }
}

