//! PSYQ=3.5
#include "ifleet.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} IfleetPillarEffect;

extern IfleetPillarEffect g_BattleEffectSlots[];

void MagicDrawIfleetPillar(void) {
    IfleetPillarEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* scratch = (MATRIX*)0x1F800000;
    s32 frame = slot->frame;

    if (frame < 10) {
        g_MagicPillarModel.color = 0;
        g_MagicPillarMat.m[0][0] = g_MagicPillarMat.m[2][2] = (frame * 0x800) / 10 + 0x2000;
        g_MagicPillarMat.m[1][1] = (frame * 0x3000) / 10;
    } else {
        frame -= 10;
        if (frame < 5) {
            g_MagicPillarMat.m[0][0] = g_MagicPillarMat.m[2][2] = 0x2800;
            g_MagicPillarMat.m[1][1] = 0x3000;
            g_MagicPillarModel.color = (frame << 12) / 5;
        } else {
            slot->state = -1;
            return;
        }
    }

    CompMatrix(&g_MagicPlace, &g_MagicPillarMat, scratch);
    CompMatrix(&g_BattleWorldView.m, scratch, scratch);
    SetRotMatrix(scratch);
    SetTransMatrix(scratch);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicPillarModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
