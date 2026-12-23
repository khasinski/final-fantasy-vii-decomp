//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct SldfangPoly {
    s32 pad0[2];
    s32 otz1;
    s32 padC[13];
    u32 xy0;
    u32 xy1;
    s32 pad48[18];
    u32 xy2;
    u32 xy3;
    s32 pad98[18];
    s32 otz0;
    CVECTOR baseColor;
    u32 color0;
    u32 color1;
} SldfangPoly;

void MagicSldfangDrawPoly(SldfangPoly* p, s32 fade, s32 maxFade) {
    POLY_G4* poly;
    u32 c0;
    u32 c1;
    s32 otz;

    DpqColor(&p->baseColor, (0x1000 / maxFade) * fade, (CVECTOR*)&p->color0);

    poly = (POLY_G4*)g_MagicPrimBuffer;
    c0 = p->color0;
    otz = (p->otz0 + p->otz1) >> 3;
    c1 = p->color1;

    *(u32*)&poly->x0 = p->xy0;
    *(u32*)&poly->x1 = p->xy1;
    *(u32*)&poly->x2 = p->xy2;
    setlen(poly, 8);
    *(u32*)&poly->r2 = c1;
    *(u32*)&poly->r3 = c1;
    *(u32*)&poly->r0 = c0;
    *(u32*)&poly->r1 = c0;
    setcode(poly, 0x3A);
    *(u32*)&poly->x3 = p->xy3;

    addPrim(&g_cDb->ot[otz], poly);
    g_MagicPrimBuffer = poly + 1;
}
