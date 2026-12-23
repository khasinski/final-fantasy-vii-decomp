//! PSYQ=3.5
//! JP: PSYQ=3.3 CC1=2.6.3
#include "ifleet.h"

void MagicDrawShockwave(void) {
    IfleetScaledEffect* slot = (IfleetScaledEffect*)&g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* scratch = (MATRIX*)0x1F800000;
    s32 frame = slot->frame;

    if (frame < 5) {
        g_MagicShockModel.color = 0;
    } else {
        frame -= 5;
        if (frame < 5) {
            g_MagicShockModel.color = (frame << 12) / 5;
        } else {
            slot->state = -1;
            return;
        }
    }

    g_MagicShockMat.m[0][0] = g_MagicShockMat.m[1][1] = ((slot->width - 0x300) * slot->frame) / 10 + 0x300;
    g_MagicShockMat.m[2][2] = ((slot->height - 0x300) * slot->frame) / 10 + 0x300;
    g_MagicShockMat.t[0] = slot->pos.vx;
    g_MagicShockMat.t[1] = slot->pos.vy;
    g_MagicShockMat.t[2] = slot->pos.vz;
    CompMatrix(&g_MagicView, &g_MagicShockMat, scratch);
    SetRotMatrix(scratch);
    SetTransMatrix(scratch);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicShockModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
