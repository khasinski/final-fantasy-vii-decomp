//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"
#include "satan_ground.h"

void MagicCopySkullVerts(SVECTOR* src) {
    s32 i;

    for (i = 0; i < SKULL_VERTICES; i++) {
        g_MagicSkullVerts[i] = src[i];
    }
}

void MagicDiffSkullVerts(SVECTOR* a, SVECTOR* b, SVECTOR* out) {
    s32 i;

    for (i = 0; i < SKULL_VERTICES; i++) {
        out[i].vx = b[i].vx - a[i].vx;
        out[i].vy = b[i].vy - a[i].vy;
        out[i].vz = b[i].vz - a[i].vz;
    }
}

// Not used: the scene calls MagicAddGround itself.
void MagicDrawSkull(void) {
    ModelRenderDesc* desc = SCRATCH_MODEL;

    desc->model = g_MagicSkullModel;
    desc->flags = MODEL_DEPTH_CUE;
    desc->uvOffset = 0;
    desc->color = 0;
    desc->tpage = BLEND_ADD;
    desc->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(desc, g_cDb->ot, 12, g_MagicPrimBuffer);
}

// Not used either. "depth" is how far the colours go to the far colour.
void MagicDrawSkullFaded(GroundWork* work, s32 depth) {
    work->model = g_MagicSkullModel;
    work->otLen = 12;
    work->flags = 0;
    work->ot = g_cDb->ot;
    work->prim = g_MagicPrimBuffer;
    g_MagicPrimBuffer = MagicAddGround(work, depth);
}
