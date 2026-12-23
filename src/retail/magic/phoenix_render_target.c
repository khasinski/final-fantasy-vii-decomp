//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern s32 g_dbIndex;
extern DB g_db[2];
extern void* g_BattleStageFirstPart;
extern void* g_BattlePrim;

extern s16 g_MagicStageDir;
extern VECTOR g_MagicStageOrigin;
extern ModelRenderDesc g_MagicStageModel;
extern MATRIX g_MagicStageMat[2];
extern TILE g_MagicClearTile;
extern DR_ENV g_MagicDrawEnv;
extern DR_AREA g_MagicDrawArea;
extern DR_OFFSET g_MagicDrawOffset;
extern u16 g_MagicDrawOffsetPos[2];

extern void* MagicDrawModelPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* prim);

// Draws the ground of the stage around "pos" from above into the video memory, where MagicDrawGround has its texture.
void MagicRenderGround(SVECTOR* pos, RECT* rect) {
    s32 ox;
    s32 oy;
    MATRIX* mat;

    if (g_MagicStageDir == 0) {
        g_MagicStageMat[0].t[0] = -pos->vx - g_MagicStageOrigin.vx;
        g_MagicStageMat[0].t[1] = -pos->vz - g_MagicStageOrigin.vz;
        g_MagicStageMat[0].t[2] = pos->vy;
        mat = &g_MagicStageMat[0];
    } else {
        g_MagicStageMat[1].t[0] = pos->vx - g_MagicStageOrigin.vx;
        g_MagicStageMat[1].t[1] = pos->vz - g_MagicStageOrigin.vz;
        g_MagicStageMat[1].t[2] = pos->vy;
        mat = &g_MagicStageMat[1];
    }

    SetDrawEnv(&g_MagicDrawEnv, &g_db[g_dbIndex ^ 1].draw);
    AddPrim(&g_cDb->otFront[1], &g_MagicDrawEnv);

    ReadGeomOffset(&ox, &oy);
    SetGeomOffset(rect->w / 2, rect->h / 2);

    SetRotMatrix(mat);
    SetTransMatrix(mat);

    g_MagicStageModel.model = g_BattleStageFirstPart;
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
