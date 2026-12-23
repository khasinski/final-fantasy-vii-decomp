//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

// The quads between two neighbouring points of a trail. All of them fade towards the far colour with
// the distance from the oldest point.
#define FADE_ALONG(level, color, far, out)                                                                               \
    SetFarColor(((CVECTOR*)&far)->r, ((CVECTOR*)&far)->g, ((CVECTOR*)&far)->b);                                        \
    DpqColor((CVECTOR*)&color, level, (CVECTOR*)&out)

#define SET_SEGMENT(prim, xyA, xyB, lastA, lastB, colorA, colorB, lastColorA, lastColorB)                              \
    *(s32*)&prim->x0 = xyA;                                                                                            \
    *(s32*)&prim->x1 = xyB;                                                                                            \
    *(s32*)&prim->x2 = lastA;                                                                                          \
    *(s32*)&prim->x3 = lastB;                                                                                          \
    *(s32*)&prim->r0 = colorA;                                                                                         \
    *(s32*)&prim->r1 = colorB;                                                                                         \
    *(s32*)&prim->r2 = lastColorA;                                                                                     \
    *(s32*)&prim->r3 = lastColorB;                                                                                     \
    setPolyG4(prim);                                                                                                   \
    setSemiTrans(prim, 1)

// One quad with an own colour for each of its edges.
void MagicAddWaveSegment(HadesDrawCtx* ctx, s32 step, s32 count) {
    s32 level = 0x1000 / count * step;
    s32 color;
    s32 lastColor;
    s32 color2;
    s32 lastColor2;
    s32 depth;
    POLY_G4* prim;

    FADE_ALONG(level, ctx->color, ctx->farColor, ctx->shaded);
    color = ctx->shaded;
    lastColor = ctx->prevShaded;
    FADE_ALONG(level, ctx->color2, ctx->farColor2, ctx->shaded2);
    prim = g_BattlePrim;
    color2 = ctx->shaded2;
    lastColor2 = ctx->prevShaded2;
    depth = (ctx->otz + ctx->prevOtz) >> 3;
    if (depth > 0) {
        SET_SEGMENT(prim, ctx->sxy[0], ctx->sxy[1], ctx->prevSxy[0], ctx->prevSxy[1], color, color2, lastColor,
                    lastColor2);
        addPrim(&g_cDb->ot[depth], prim);
        prim++;
    }
    g_BattlePrim = prim;
}

// The wall between two rings of points.
void MagicAddTubeSegment(HadesDrawCtx* ctx, s32 step, s32 count, s32 sides) {
    s32 i = 0x1000 / count * step; // the level first, then the side
    s32 color;
    s32 lastColor;
    s32 depth;
    s32 next;
    POLY_G4* prim;

    FADE_ALONG(i, ctx->color, ctx->farColor, ctx->shaded);
    prim = g_BattlePrim;
    color = ctx->shaded;
    lastColor = ctx->prevShaded;
    for (i = 0; i < sides; i++) {
        next = i + 1;
        if (next >= sides) {
            next = 0;
        }
        depth = (g_MagicCircleVerts[i].pad + g_MagicCircleVerts[next].pad) >> 3;
        if (depth > 0) {
            SET_SEGMENT(prim, g_MagicCircleSxy[i], g_MagicCircleSxy[next], g_MagicPrevCircleSxy[i],
                        g_MagicPrevCircleSxy[next], color, color, lastColor, lastColor);
            addPrim(&g_cDb->ot[depth], prim);
            prim++;
        }
    }
    g_BattlePrim = prim;
}

// Two quads that share the edge in the middle.
void MagicAddCrestSegment(HadesDrawCtx* ctx, s32 step, s32 count) {
    s32 level = 0x1000 / count * step;
    s32 color;
    s32 lastColor;
    s32 color2;
    s32 lastColor2;
    s32 depth;
    POLY_G4* prim;

    FADE_ALONG(level, ctx->color, ctx->farColor, ctx->shaded);
    color = ctx->shaded;
    lastColor = ctx->prevShaded;
    FADE_ALONG(level, ctx->color2, ctx->farColor2, ctx->shaded2);
    prim = g_BattlePrim;
    color2 = ctx->shaded2;
    lastColor2 = ctx->prevShaded2;
    depth = (ctx->otz + ctx->prevOtz) >> 3;
    if (depth > 0) {
        SET_SEGMENT(prim, ctx->sxy[0], ctx->sxy[2], ctx->prevSxy[0], ctx->prevSxy[2], color, color2, lastColor,
                    lastColor2);
        addPrim(&g_cDb->ot[depth], prim);
        prim++;
        SET_SEGMENT(prim, ctx->sxy[2], ctx->sxy[1], ctx->prevSxy[2], ctx->prevSxy[1], color2, color, lastColor2,
                    lastColor);
        addPrim(&g_cDb->ot[depth], prim);
        prim++;
    }
    g_BattlePrim = prim;
}

// One quad in one colour.
void MagicAddRibbonSegment(HadesDrawCtx* ctx, s32 step, s32 count) {
    s32 level = 0x1000 / count * step;
    s32 color;
    s32 lastColor;
    s32 depth;
    POLY_G4* prim;

    FADE_ALONG(level, ctx->color, ctx->farColor, ctx->shaded);
    prim = g_BattlePrim;
    color = ctx->shaded;
    lastColor = ctx->prevShaded;
    depth = (ctx->otz + ctx->prevOtz) >> 3;
    if (depth > 0) {
        SET_SEGMENT(prim, ctx->sxy[0], ctx->sxy[1], ctx->prevSxy[0], ctx->prevSxy[1], color, color, lastColor,
                    lastColor);
        addPrim(&g_cDb->ot[depth], prim);
        prim++;
    }
    g_BattlePrim = prim;
}
