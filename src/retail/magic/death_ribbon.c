//! PSYQ=3.3 CC1=2.6.3
#include "death.h"

extern SVECTOR g_MagicDeathPoints[DEATH_POINTS];

// Eight quads between the points of the last two calls below.
void MagicAddDeathRibbon(MagicDeathTrail* trail, s32 color, s32 lastColor) {
    POLY_G4* prim = g_MagicPrimBuffer;
    s32 depth;
    s32 next;
    s32 i;

    for (i = 0; i < DEATH_POINTS - 1; prim++) {
        next = i + 1;
        depth = trail->depths[i] + trail->depths[next] + trail->lastDepths[i] + trail->lastDepths[next];
        *(s32*)&prim->x0 = trail->points[next];
        *(s32*)&prim->x1 = trail->points[i];
        *(s32*)&prim->x2 = trail->lastPoints[next];
        *(s32*)&prim->x3 = trail->lastPoints[i];
        depth >>= 4;
        *(s32*)&prim->r0 = color;
        *(s32*)&prim->r1 = color;
        *(s32*)&prim->r2 = lastColor;
        *(s32*)&prim->r3 = lastColor;
        setPolyG4(prim);
        setSemiTrans(prim, 1);
        addPrim(&g_cDb->ot[depth], prim);
        i = next;
    }
    g_MagicPrimBuffer = prim;
}

// Halves the way from the grip to the tip three times, all at the height of the grip.
void MagicProjectDeathPoints(MagicDeathTrail* trail, SVECTOR* grip, SVECTOR* tip) {
    s32 i;

    g_MagicDeathPoints[0] = *grip;
    g_MagicDeathPoints[8] = *tip;
    g_MagicDeathPoints[4].vx = (g_MagicDeathPoints[0].vx + g_MagicDeathPoints[8].vx) >> 1;
    g_MagicDeathPoints[4].vz = (g_MagicDeathPoints[0].vz + g_MagicDeathPoints[8].vz) >> 1;
    g_MagicDeathPoints[2].vx = (g_MagicDeathPoints[0].vx + g_MagicDeathPoints[4].vx) >> 1;
    g_MagicDeathPoints[2].vz = (g_MagicDeathPoints[0].vz + g_MagicDeathPoints[4].vz) >> 1;
    g_MagicDeathPoints[6].vx = (g_MagicDeathPoints[4].vx + g_MagicDeathPoints[8].vx) >> 1;
    g_MagicDeathPoints[6].vz = (g_MagicDeathPoints[4].vz + g_MagicDeathPoints[8].vz) >> 1;
    g_MagicDeathPoints[1].vx = (g_MagicDeathPoints[0].vx + g_MagicDeathPoints[2].vx) >> 1;
    g_MagicDeathPoints[1].vz = (g_MagicDeathPoints[0].vz + g_MagicDeathPoints[2].vz) >> 1;
    g_MagicDeathPoints[3].vx = (g_MagicDeathPoints[2].vx + g_MagicDeathPoints[4].vx) >> 1;
    g_MagicDeathPoints[3].vz = (g_MagicDeathPoints[2].vz + g_MagicDeathPoints[4].vz) >> 1;
    g_MagicDeathPoints[5].vx = (g_MagicDeathPoints[4].vx + g_MagicDeathPoints[6].vx) >> 1;
    g_MagicDeathPoints[5].vz = (g_MagicDeathPoints[4].vz + g_MagicDeathPoints[6].vz) >> 1;
    g_MagicDeathPoints[7].vx = (g_MagicDeathPoints[6].vx + g_MagicDeathPoints[8].vx) >> 1;
    g_MagicDeathPoints[7].vz = (g_MagicDeathPoints[6].vz + g_MagicDeathPoints[8].vz) >> 1;
    for (i = 0; i < DEATH_POINTS; i++) {
        g_MagicDeathPoints[i].vy = grip->vy;
        trail->depths[i] = RotTransPers(&g_MagicDeathPoints[i], &trail->points[i], &trail->depthCue, &trail->flag);
    }
}
