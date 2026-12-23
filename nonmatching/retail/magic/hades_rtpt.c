//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"
#include <inline_c.h>
#include <gtemac.h>

typedef struct HadesProjectCtx {
    u8 pad00[0x1C];
    s32 otz;
    u8 pad20[0x48];
    s32 sxy0;
    s32 sxy1;
    s32 sxy2;
} HadesProjectCtx;

void MagicHadesProjectTri(HadesProjectCtx* ctx, SVECTOR* v0, SVECTOR* v1, SVECTOR* v2) {
    gte_ldv3(v0, v1, v2);
    gte_rtpt();
    gte_stsxy3(&ctx->sxy0, &ctx->sxy1, &ctx->sxy2);
    gte_stszotz(&ctx->otz);
}
