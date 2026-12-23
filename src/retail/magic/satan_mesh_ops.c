//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"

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
    desc->tpage = 0x20;
    desc->clut = 0;
    g_MagicPrim = BattleModelAddPrims(desc, g_cDb->ot, 12, g_MagicPrim);
}

void MagicDrawSatanTerrainCustom(SatanTerrainDrawDesc* desc) {
    desc->model = g_MagicTerrainModel;
    desc->shift = 12;
    desc->flag = 0;
    desc->ot = g_cDb->ot;
    desc->prim = g_MagicPrim;
    g_MagicPrim = MagicDrawTerrainCustom(desc);
}
