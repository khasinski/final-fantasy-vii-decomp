//! PSYQ=3.3 CC1=2.6.3
#include "timedmg.h"

// A disc of 16 rings that sinks towards its centre, and the primitives that show the copied screen on it.
void MagicInitRippleMesh(void) {
    TimeDmgCell* cell;
    s32 radius;
    s32 depth;
    s32 angle;
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 17; i++) {
        radius = i * g_MagicMargin / 16;
        depth = ((g_MagicMargin - radius) << 12) / g_MagicMargin;
        depth = (depth * depth) >> 12;
        for (j = 0; j < 16; j++) {
            angle = j * 0x100;
            g_MagicGridPts[i][j].vx = (radius * rsin(angle)) >> 12;
            g_MagicGridPts[i][j].vy = (radius * rcos(angle)) >> 12;
            g_MagicGridDepths[i][j] = depth;
        }
    }
    for (i = 0; i < 16; i++) {
        for (j = 0; j < 16; j++) {
            cell = &g_MagicCells[i][j];
            cell->corners[0] = &g_MagicGridPts[i][j];
            cell->corners[1] = &g_MagicGridPts[i][(j + 1) % 16];
            cell->corners[2] = &g_MagicGridPts[i + 1][j];
            cell->corners[3] = &g_MagicGridPts[i + 1][(j + 1) % 16];
            for (k = 0; k < 2; k++) {
                SetPolyFT4(&cell->prims[k]);
                cell->prims[k].u0 = cell->corners[0]->vx + g_MagicMargin;
                cell->prims[k].v0 = cell->corners[0]->vy + g_MagicMargin;
                cell->prims[k].u1 = cell->corners[1]->vx + g_MagicMargin;
                cell->prims[k].v1 = cell->corners[1]->vy + g_MagicMargin;
                cell->prims[k].u2 = cell->corners[2]->vx + g_MagicMargin;
                cell->prims[k].v2 = cell->corners[2]->vy + g_MagicMargin;
                cell->prims[k].u3 = cell->corners[3]->vx + g_MagicMargin;
                cell->prims[k].v3 = cell->corners[3]->vy + g_MagicMargin;
                cell->prims[k].r0 = cell->prims[k].g0 = cell->prims[k].b0 = 0x80;
                cell->prims[k].tpage = 0x10C;
                if (i != 0 || j != 0) {
                    CatPrim(&cell[-1].prims[k], &cell->prims[k]);
                }
            }
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 16; j++) {
            SetPolyF3(&g_MagicMask[i][j]);
            g_MagicMask[i][j].r0 = g_MagicMask[i][j].g0 = g_MagicMask[i][j].b0 = 0;
            if (j != 0) {
                CatPrim(&g_MagicMask[i][j - 1], &g_MagicMask[i][j]);
            }
        }
        INIT_SCREEN_COPY(&g_MagicScreenCopy[i]);
        g_MagicScreenCopy[i].to.vx = 0x300;
        g_MagicScreenCopy[i].to.vy = 0;
        g_MagicScreenCopy[i].w = g_MagicScreenCopy[i].h = g_MagicCopySize + 1;
    }
}
