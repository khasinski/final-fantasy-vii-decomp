//! PSYQ=3.5
#include "ifleet.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 scaleXY;
    s16 scaleZ;
    s16 pad10[8];
} IfleetShockEffect;

extern IfleetShockEffect g_BattleEffectSlots[];

void MagicDrawIfleetShockwave(void) {
    IfleetShockEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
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

    g_MagicShockMat.m[0][0] = g_MagicShockMat.m[1][1] = ((slot->scaleXY - 0x300) * slot->frame) / 10 + 0x300;
    g_MagicShockMat.m[2][2] = ((slot->scaleZ - 0x300) * slot->frame) / 10 + 0x300;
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
