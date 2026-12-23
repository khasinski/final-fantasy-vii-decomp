//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"
#include <psxsdk/inline_c.h>

void MagicDrawDiscFan(TifaDrawCtx* ctx, s32 count, u32 centerColor, u32 edgeColor) {
    POLY_G3* prim;
    s32 i;

    ctx->center.vx = ctx->center.vy = ctx->center.vz = 0;
    gte_ldv0(&ctx->center);
    gte_rtps();
    gte_stsxy(&ctx->centerSxy);
    gte_stszotz(&ctx->otz);

    prim = g_MagicPrimBuffer;
    gte_ldv0(&g_MagicCircleVerts[0]);
    gte_rtps();
    gte_stsxy(&ctx->curOuterSxy);

    for (i = 1; i <= count; i++) {
        ctx->prevOuterSxy = ctx->curOuterSxy;
        gte_ldv0(&g_MagicCircleVerts[i == count ? 0 : i]);
        gte_rtps();
        gte_stsxy(&ctx->curOuterSxy);

        *(s32*)&prim->x0 = ctx->centerSxy;
        *(s32*)&prim->x1 = ctx->curOuterSxy;
        *(s32*)&prim->x2 = ctx->prevOuterSxy;
        setlen(prim, 6);
        *(u32*)&prim->r0 = centerColor;
        *(u32*)&prim->r1 = *(u32*)&prim->r2 = edgeColor;
        setcode(prim, 0x32);
        addPrim(&g_cDb->ot[ctx->otz >> 2], prim);
        prim++;
    }
    g_MagicPrimBuffer = prim;
}

void MagicDrawRingQuad(TifaDrawCtx* ctx, s32 count, u32 outerColor, u32 innerColor) {
    POLY_G4* prim;
    s32 i;

    prim = g_MagicPrimBuffer;
    gte_ldv0(&g_MagicOuterRing[0]);
    gte_rtps();
    gte_stsxy(&ctx->curOuterSxy);

    gte_ldv0(&g_MagicInnerRing[0]);
    gte_rtps();
    gte_stsxy(&ctx->curInnerSxy);
    gte_stszotz(&ctx->otz);

    for (i = 1; i <= count; i++) {
        ctx->prevOuterSxy = ctx->curOuterSxy;
        ctx->prevInnerSxy = ctx->curInnerSxy;
        gte_ldv0(&g_MagicOuterRing[i == count ? 0 : i]);
        gte_rtps();
        gte_stsxy(&ctx->curOuterSxy);

        gte_ldv0(&g_MagicInnerRing[i == count ? 0 : i]);
        gte_rtps();
        gte_stsxy(&ctx->curInnerSxy);

        *(s32*)&prim->x0 = ctx->prevOuterSxy;
        *(s32*)&prim->x1 = ctx->curOuterSxy;
        *(s32*)&prim->x2 = ctx->prevInnerSxy;
        *(s32*)&prim->x3 = ctx->curInnerSxy;
        setlen(prim, 8);
        *(u32*)&prim->r0 = *(u32*)&prim->r1 = outerColor;
        *(u32*)&prim->r2 = *(u32*)&prim->r3 = innerColor;
        setcode(prim, 0x3A);
        addPrim(&g_cDb->ot[ctx->otz >> 2], prim);
        prim++;
    }
    g_MagicPrimBuffer = prim;
}
