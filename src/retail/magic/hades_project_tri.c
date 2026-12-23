//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"
#include <psxsdk/inline_c.h>

void MagicProjectTri(HadesDrawCtx* ctx, SVECTOR* v0, SVECTOR* v1, SVECTOR* v2) {
    gte_ldv3(v0, v1, v2);
    gte_rtpt();
    gte_stsxy3(&ctx->sxy[0], &ctx->sxy[1], &ctx->sxy[2]);
    gte_stszotz(&ctx->otz);
}
