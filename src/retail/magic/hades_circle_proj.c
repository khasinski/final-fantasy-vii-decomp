//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"
#include <psxsdk/inline_c.h>

void MagicProjectRingVerts(HadesDrawCtx* ctx, s32 count) {
    s32 i;

    gte_ldv0(&g_MagicCircleVerts[0]);
    gte_rtps();
    gte_stsxy(&g_MagicCircleSxy[0]);
    gte_stszotz(&ctx->otz);
    for (i = 1; i < count; i++) {
        gte_ldv0(&g_MagicCircleVerts[i]);
        gte_rtps();
        g_MagicCircleVerts[i - 1].pad = ctx->otz;
        gte_stsxy(&g_MagicCircleSxy[i]);
        gte_stszotz(&ctx->otz);
    }
    g_MagicCircleVerts[i - 1].pad = ctx->otz;
}

void MagicBuildCircleVerts(HadesDrawCtx* ctx, SVECTOR* center, s32 count, s32 radius) {
    s32 i;
    s32 step = 0x1000 / count;

    ctx->edge[0].vx = ctx->edge[0].vy = 0;
    ctx->edge[0].vz = radius;
    ctx->rot.vx = ctx->rot.vy = ctx->rot.vz = 0;
    for (i = 0; i < count; i++) {
        ctx->rot.vy += step;
        RotMatrix(&ctx->rot, &ctx->mat);
        ApplyMatrixSV(&ctx->mat, &ctx->edge[0], &ctx->edge[1]);
        g_MagicCircleVerts[i].vx = center->vx + ctx->edge[1].vx;
        g_MagicCircleVerts[i].vy = center->vy + ctx->edge[1].vy;
        g_MagicCircleVerts[i].vz = center->vz + ctx->edge[1].vz;
    }
}
