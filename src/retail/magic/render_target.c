//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern s32 g_dbIndex;
extern DB g_db[2];
extern void* g_BattleStageFirstPart;
extern void* g_BattlePrim;

extern ModelRenderDesc g_MagicStageModel;
extern TILE g_MagicClearTile;
extern POLY_FT4 g_MagicBgPoly;
extern DR_ENV g_MagicDrawEnv;
extern DR_AREA g_MagicDrawArea;
extern DR_OFFSET g_MagicDrawOffset;
extern u16 g_MagicDrawOffsetPos[2];

void* MagicAddModelPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer);

// Draws the ground of the stage into another part of the video memory, where the effect takes it from as a texture.
// The primitives go into the list in reverse.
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
#ifdef RENDER_STAGE_FADE
    SetFarColor(g_BattleStageFarColor.r, g_BattleStageFarColor.g, g_BattleStageFarColor.b);
    g_MagicStageModel.color = g_BattleStageFade;
#endif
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
