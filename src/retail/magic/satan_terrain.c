//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"
#include "satan_ground.h"

void MagicCopyTerrainVerts(SVECTOR* src) {
    s32 i;

    for (i = 0; i < TERRAIN_VERTICES; i++) {
        g_MagicTerrainVerts[i] = src[i];
    }
}

void MagicDiffTerrainVerts(SVECTOR* a, SVECTOR* b, SVECTOR* out) {
    s32 i;

    for (i = 0; i < TERRAIN_VERTICES; i++) {
        out[i].vx = b[i].vx - a[i].vx;
        out[i].vy = b[i].vy - a[i].vy;
        out[i].vz = b[i].vz - a[i].vz;
    }
}

void MagicDrawSatanTerrain(void) {
    ModelRenderDesc* desc = SCRATCH_MODEL;

    desc->model = g_MagicTerrainModel;
    desc->flags = MODEL_DEPTH_CUE;
    desc->uvOffset = 0;
    desc->color = 0;
    desc->tpage = BLEND_ADD;
    desc->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(desc, g_cDb->ot, 12, g_MagicPrimBuffer);
}

void MagicDrawSatanTerrainCustom(GroundWork* work, s32 depth) {
    work->model = (s32*)g_MagicTerrainModel;
    work->otLen = 12;
    work->flags = 0;
    work->ot = g_cDb->ot;
    work->prim = g_MagicPrimBuffer;
    g_MagicPrimBuffer = MagicAddGround(work, depth);
}
