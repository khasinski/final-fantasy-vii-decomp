//! PSYQ=3.3 CC1=2.6.3
#include "timedmg.h"

// Copy the screen around (x, y) to the texture page, black it out and draw the copy on the rippling grid.
void MagicDrawRippleMesh(s32 x, s32 y) {
    s32 i;
    s32 j;

    for (i = 0; i < 16; i++) {
        for (j = 0; j < 16; j++) {
            g_MagicCells[i][j].prims[g_dbIndex].x0 = g_MagicCells[i][j].corners[0]->vx + x;
            g_MagicCells[i][j].prims[g_dbIndex].y0 = g_MagicCells[i][j].corners[0]->vy + y;
            g_MagicCells[i][j].prims[g_dbIndex].x1 = g_MagicCells[i][j].corners[1]->vx + x;
            g_MagicCells[i][j].prims[g_dbIndex].y1 = g_MagicCells[i][j].corners[1]->vy + y;
            g_MagicCells[i][j].prims[g_dbIndex].x2 = g_MagicCells[i][j].corners[2]->vx + x;
            g_MagicCells[i][j].prims[g_dbIndex].y2 = g_MagicCells[i][j].corners[2]->vy + y;
            g_MagicCells[i][j].prims[g_dbIndex].x3 = g_MagicCells[i][j].corners[3]->vx + x;
            g_MagicCells[i][j].prims[g_dbIndex].y3 = g_MagicCells[i][j].corners[3]->vy + y;
        }
    }
    // The angle comes from j, which stays 16: all sixteen triangles of the mask are the same.
    for (i = 0; i < 16; i++) {
        g_MagicMask[g_dbIndex][i].x0 = x;
        g_MagicMask[g_dbIndex][i].y0 = y;
        g_MagicMask[g_dbIndex][i].x1 = ((rsin(j * 0x100) * g_MagicMargin) >> 12) + x;
        g_MagicMask[g_dbIndex][i].y1 = ((rcos(j * 0x100) * g_MagicMargin) >> 12) + y;
        g_MagicMask[g_dbIndex][i].x2 = ((rsin((j + 1) * 0x100) * g_MagicMargin) >> 12) + x;
        g_MagicMask[g_dbIndex][i].y2 = ((rcos((j + 1) * 0x100) * g_MagicMargin) >> 12) + y;
    }
    AddPrims(&g_cDb->otFront[2], &g_MagicCells[0][0].prims[g_dbIndex], &g_MagicCells[15][15].prims[g_dbIndex]);
    AddPrims(&g_cDb->otFront[2], &g_MagicMask[g_dbIndex][0], &g_MagicMask[g_dbIndex][15]);
    INIT_SCREEN_COPY(&g_MagicScreenCopy[g_dbIndex]);
    g_MagicScreenCopy[g_dbIndex].from.vx = x - g_MagicMargin;
    g_MagicScreenCopy[g_dbIndex].from.vy = y - g_MagicMargin + (g_dbIndex ^ 1) * 240;
    AddPrim(&g_cDb->otFront[2], &g_MagicScreenCopy[g_dbIndex]);
}
