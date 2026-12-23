//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern void* g_BattlePrim;

void MagicAddLine(SVECTOR* from, SVECTOR* to, s32 color) {
    LINE_G2* prim = g_BattlePrim;
    long depthCue;
    long flag;
    s32 depth;

    depth = RotTransPers(from, (long*)&prim->x0, &depthCue, &flag);
    RotTransPers(to, (long*)&prim->x1, &depthCue, &flag);
    *(s32*)&prim->r0 = color;
    *(s32*)&prim->r1 = color;
    setLineG2(prim);
    setSemiTrans(prim, 1);
    addPrim(&g_cDb->ot[depth >> 2], prim);
    prim++;
    g_BattlePrim = prim;
}
