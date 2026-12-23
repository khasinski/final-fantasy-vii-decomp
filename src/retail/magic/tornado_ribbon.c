//! PSYQ=3.3 CC1=2.6.3
#include "tornado_trail.h"

// The same spiral, drawn as a ribbon that gets brighter towards its head.
void MagicDrawRibbon(MagicTrail* trail) {
#ifdef WHIRL
    s32 color = 0x3A000000;
#endif
    SVECTOR* point = TRAIL_POINT;
    SVECTOR* angles = TRAIL_ANGLES;
    SVECTOR* v0 = (SVECTOR*)0x1F800010;
    SVECTOR* v1 = (SVECTOR*)0x1F800018;
    SVECTOR* v2 = (SVECTOR*)0x1F800020;
    SVECTOR* v3 = (SVECTOR*)0x1F800028;
    MATRIX* rotation = (MATRIX*)0x1F800030;
#ifndef WHIRL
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
            STEP_TRAIL(trail, point, angles, rotation);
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
