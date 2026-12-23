//! PSYQ=3.3 CC1=2.6.3
#include "alex.h"

// Draws the ground of the stage into a part of VRAM, to be used as the texture of a mesh.
// The packets are linked in reverse: the drawing environment is put back last.
void MagicRenderStageToRect(MATRIX* mat, RECT* rect) {
    s32 ox;
    s32 oy;

    SetDrawEnv(&g_MagicDrawEnv, &g_db[g_dbIndex ^ 1].draw);
    AddPrim(&g_cDb->otFront[1], &g_MagicDrawEnv);

    g_MagicBgPoly.x1 = g_MagicBgPoly.x3 = rect->w;
    g_MagicBgPoly.y2 = g_MagicBgPoly.y3 = rect->h;
    AddPrim(&g_cDb->otFront[1], &g_MagicBgPoly);

    ReadGeomOffset(&ox, &oy);
    SetGeomOffset(rect->w / 2, rect->h / 2);
    SetRotMatrix(mat);
    SetTransMatrix(mat);
    g_MagicStageModel.model = g_BattleStageFirstPart;
    SetFarColor(g_BattleStageFarColor.r, g_BattleStageFarColor.g, g_BattleStageFarColor.b);
    g_MagicStageModel.color = g_BattleStageFade;
    g_BattlePrim = MagicAddModelPrims(&g_MagicStageModel, &g_cDb->otFront[1], 0, g_BattlePrim);
    SetGeomOffset(ox, oy);

    g_MagicClearTile.w = rect->w;
    g_MagicClearTile.h = rect->h;
    AddPrim(&g_cDb->otFront[1], &g_MagicClearTile);

    SetDrawArea(&g_MagicDrawArea, rect);
    AddPrim(&g_cDb->otFront[1], &g_MagicDrawArea);

    g_MagicDrawOffsetPos[0] = rect->x;
    g_MagicDrawOffsetPos[1] = rect->y;
    SetDrawOffset(&g_MagicDrawOffset, g_MagicDrawOffsetPos);
    AddPrim(&g_cDb->otFront[1], &g_MagicDrawOffset);
}
