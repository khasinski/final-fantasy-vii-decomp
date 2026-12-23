//! PSYQ=3.3 CC1=2.6.3
#include "death.h"

// The quad between a blade and the one before it, in two given colors. Not used.
void MagicAddDeathQuad(MagicDeathTrail* trail, s32 color, s32 lastColor) {
    POLY_G4* prim = g_MagicPrimBuffer;
    s32 depth = (trail->lastDepth + trail->depth) >> 3;

    *(s32*)&prim->x0 = trail->points[1];
    *(s32*)&prim->x1 = trail->points[0];
    *(s32*)&prim->x2 = trail->lastPoints[1];
    *(s32*)&prim->x3 = trail->lastPoints[0];
    *(s32*)&prim->r0 = color;
    *(s32*)&prim->r1 = color;
    *(s32*)&prim->r2 = lastColor;
    *(s32*)&prim->r3 = lastColor;
    setPolyG4(prim);
    setSemiTrans(prim, 1);
    addPrim(&g_cDb->ot[depth], prim);
    prim++;
    g_MagicPrimBuffer = prim;
}

// The same quad for a blade of the swing: the step sets how far its color has faded.
void MagicDrawDeathTrail(MagicDeathTrail* trail, s32 step, s32 count) {
    POLY_G4* prim;
    s32 depth;
    s32 color;
    s32 lastColor;

    DpqColor((CVECTOR*)&trail->colors[TRAIL_COLOR], 0x1000 / count * step, (CVECTOR*)&trail->colors[TRAIL_FADED]);
    prim = g_MagicPrimBuffer;
    color = trail->colors[TRAIL_FADED];
    lastColor = trail->colors[TRAIL_LAST_FADED];
    depth = (trail->lastDepth + trail->depth) >> 3;
    *(s32*)&prim->x0 = trail->points[0];
    *(s32*)&prim->x1 = trail->points[1];
    *(s32*)&prim->x2 = trail->lastPoints[0];
    *(s32*)&prim->x3 = trail->lastPoints[1];
    *(s32*)&prim->r0 = color;
    *(s32*)&prim->r1 = color;
    *(s32*)&prim->r2 = lastColor;
    *(s32*)&prim->r3 = lastColor;
    setPolyG4(prim);
    setSemiTrans(prim, 1);
    addPrim(&g_cDb->ot[depth], prim);
    prim++;
    g_MagicPrimBuffer = prim;
}
