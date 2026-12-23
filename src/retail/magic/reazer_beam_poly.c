//! PSYQ=3.3 CC1=2.6.3
#include "reazer.h"

void MagicDrawReazerBeamPolys(ReazerBeamState* beam, s32 step, s32 total, s32 useStored) {
    u32 c0;
    u32 c1;
    s32 otz;
    s32 i;
    POLY_G4* poly;

    if (useStored != 0) {
        c0 = *(u32*)&beam->color1;
        c1 = *(u32*)&beam->color0;
    } else {
        SetFarColor(0x68, 0x28, 0x28);
        DpqColor(&beam->baseColor, (0x1000 / total) * step, &beam->color0);
        c0 = *(u32*)&beam->color0;
        c1 = *(u32*)&beam->color1;
    }

    otz = (beam->otz1 + beam->otz0) >> 3;
    poly = (POLY_G4*)g_MagicPrim;
    for (i = 0; i < 4; i++) {
        *(u_long*)&poly->x0 = beam->xy0[i];
        *(u_long*)&poly->x1 = beam->xy0[(i + 1) & 3];
        *(u_long*)&poly->x2 = beam->xy1[i];
        *(u_long*)&poly->x3 = beam->xy1[(i + 1) & 3];
        *(u32*)&poly->r0 = c0;
        *(u32*)&poly->r1 = c0;
        *(u32*)&poly->r2 = c1;
        *(u32*)&poly->r3 = c1;
        setlen(poly, 8);
        poly->code = 0x3A;
        addPrim(&g_cDb->ot[otz], poly);
        poly++;
    }
    g_MagicPrim = poly;
}
