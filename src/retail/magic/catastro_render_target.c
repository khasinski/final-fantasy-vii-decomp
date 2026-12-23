//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern s32 g_dbIndex;
extern DB g_db[2];
extern void* g_BattleStageFirstPart;
extern void* g_BattlePrim;
extern CVECTOR g_BattleStageFarColor;
extern s16 g_BattleStageFade;

extern ModelRenderDesc g_MagicStageModel;
extern MATRIX g_MagicStageMat;
extern TILE g_MagicClearTile;
extern DR_ENV g_MagicDrawEnv;
extern DR_AREA g_MagicDrawArea;
extern DR_OFFSET g_MagicDrawOffset;
extern u16 g_MagicDrawOffsetPos[2];

extern void* MagicDrawModelPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* prim);

void MagicRenderCatastroStage(SVECTOR* pos, RECT* rect) {
    s32 ox;
    s32 oy;

    g_MagicStageMat.t[0] = -pos->vz / 4;
    g_MagicStageMat.t[1] = -pos->vx / 4;
    g_MagicStageMat.t[2] = pos->vy;

    SetDrawEnv(&g_MagicDrawEnv, &g_db[g_dbIndex ^ 1].draw);
    AddPrim(&g_cDb->otFront[1], &g_MagicDrawEnv);

    ReadGeomOffset(&ox, &oy);
    SetGeomOffset(rect->w / 2, rect->h / 2);
    SetRotMatrix(&g_MagicStageMat);
    SetTransMatrix(&g_MagicStageMat);

    g_MagicStageModel.model = g_BattleStageFirstPart;
    g_MagicStageModel.color = g_BattleStageFade;
    SetFarColor(g_BattleStageFarColor.r, g_BattleStageFarColor.g, g_BattleStageFarColor.b);
    g_BattlePrim = MagicDrawModelPrims(&g_MagicStageModel, &g_cDb->otFront[1], 0, g_BattlePrim);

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
