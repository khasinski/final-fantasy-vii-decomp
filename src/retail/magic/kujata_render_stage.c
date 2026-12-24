//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"
#include "effect_data.h"

extern s32 g_dbIndex;
extern DB g_db[2];
extern s32* g_BattleStageFirstPart;

extern ModelRenderDesc g_MagicStageModel;
extern ModelRenderDesc g_MagicPitModel;
extern TILE g_MagicClearTile;
extern MATRIX g_MagicPitMat;
extern DR_ENV g_MagicDrawEnv;
extern DR_AREA g_MagicDrawArea;
extern DR_OFFSET g_MagicDrawOffset;
extern u16 g_MagicDrawOffsetPos[2];

void* MagicAddModelPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer);

#define PIT_RADIUS 900
#define PIT_CORNERS 16
#define PIT_UV ((s16)0xF37F) // the same texel everywhere

// Draws the ground of the stage into another part of the video memory, where the effect takes it from as a texture,
// with a round pit in it. The primitives go into the list in reverse.
void MagicRenderStageToRect(MATRIX* mat, RECT* rect) {
    MATRIX pit;
    SVECTOR centre;
    SVECTOR from;
    SVECTOR to;
    s32 ox;
    s32 oy;
    s32 p;
    s32 flag;
    POLY_FT3* poly;
    s32 i;

    SetDrawEnv(&g_MagicDrawEnv, &g_db[g_dbIndex ^ 1].draw);
    AddPrim(&g_cDb->otFront[1], &g_MagicDrawEnv);

    ReadGeomOffset(&ox, &oy);
    SetGeomOffset(rect->w / 2, rect->h / 2);

    if (g_MagicPlaceAngle.vy == 0) {
        g_MagicPitMat.t[2] = g_MagicPlace.t[2] + KUJATA_SCENE_Z;
    } else {
        g_MagicPitMat.t[2] = g_MagicPlace.t[2] - KUJATA_SCENE_Z;
    }
    CompMatrix(mat, &g_MagicPitMat, &pit);
    SetRotMatrix(&pit);
    SetTransMatrix(&pit);
    poly = g_BattlePrim;
    centre.vy = centre.vx = centre.vz = 0;
    from.vy = to.vy = 0;
    for (i = 0; i < PIT_CORNERS; i++) {
        from.vx = (rsin(i * 0x100) * PIT_RADIUS) >> 12;
        from.vz = (rcos(i * 0x100) * PIT_RADIUS) >> 12;
        to.vx = (rsin(i * 0x100 + 0x100) * PIT_RADIUS) >> 12;
        to.vz = (rcos(i * 0x100 + 0x100) * PIT_RADIUS) >> 12;
        RotTransPers3(&centre, &from, &to, (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2, &p, &flag);
        poly->tag = 7 << 24;
        *(u32*)&poly->r0 = 0x26 << 24;
        *(s16*)&poly->u0 = *(s16*)&poly->u1 = *(s16*)&poly->u2 = PIT_UV;
        poly->tpage = TPAGE(2, 1, 0, 256);
        AddPrim(&g_cDb->otFront[1], poly);
        poly++;
    }
    g_BattlePrim = poly;
    BattleAddDrawModePrim(&g_cDb->otFront[1], BLEND_ADD);
    g_BattlePrim = MagicAddModelPrims(&g_MagicPitModel, &g_cDb->otFront[1], 0, g_BattlePrim);
    BattleAddDrawModePrim(&g_cDb->otFront[1], BLEND_SUBTRACT);

    SetRotMatrix(mat);
    SetTransMatrix(mat);
    g_MagicStageModel.model = g_BattleStageFirstPart;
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
