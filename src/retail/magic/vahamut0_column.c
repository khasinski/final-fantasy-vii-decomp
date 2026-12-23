//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

// The column could stay wide for some frames first. That time is zero, but the test for it is in the code.
#define COLUMN_START 0
#define COLUMN_FRAMES 15

// The column of light where the blast lands. It gets thinner from the start.
void MagicDrawColumn(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;
    s32 frame;

    if (g_MagicColumnModel.model == NULL) {
        g_MagicColumnModel.model = (s32*)FILE_PART(g_MagicFile, 4);
        effect->pos.vx = effect->pos.vy = effect->pos.vz = 0;
    }

    frame = effect->frame;
    if (frame < COLUMN_START) {
        g_MagicColumnMat.m[0][0] = 0x7000;
    } else {
        frame -= COLUMN_START;
        if (frame < COLUMN_FRAMES) {
            g_MagicColumnMat.m[0][0] = (-(((frame << 12) / COLUMN_FRAMES) * 0x7000) >> 12) + 0x7000;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    RotTrans(&effect->pos, (VECTOR*)g_MagicColumnMat.t, &g_MagicColumnWork->flag);
    SetRotMatrix(&g_MagicColumnMat);
    SetTransMatrix(&g_MagicColumnMat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicColumnModel, g_cDb->ot, 12, g_BattlePrim);
    SetRotMatrix(&g_MagicColumnCoreMat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicColumnCoreModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
