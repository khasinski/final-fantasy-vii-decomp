//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[10];
} Vahamut0ColumnEffect;

extern Vahamut0ColumnEffect g_BattleEffectSlots[];

// The column could stay wide for some frames first. That time is zero, but the test for it is in the code.
#define COLUMN_START 0
#define COLUMN_FRAMES 15

// The column of light where the blast lands. It gets thinner from the start.
void MagicDrawColumn(void) {
    Vahamut0ColumnEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;

    if (g_MagicColumnModel.model == NULL) {
        g_MagicColumnModel.model = (s32*)FILE_PART(g_MagicFile, 4);
        slot->pos.vx = slot->pos.vy = slot->pos.vz = 0;
    }

    frame = slot->frame;
    if (frame < COLUMN_START) {
        g_MagicColumnMat.m[0][0] = 0x7000;
    } else {
        frame -= COLUMN_START;
        if (frame < COLUMN_FRAMES) {
            g_MagicColumnMat.m[0][0] = (-(((frame << 12) / COLUMN_FRAMES) * 0x7000) >> 12) + 0x7000;
        } else {
            slot->state = -1;
            return;
        }
    }

    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    RotTrans(&slot->pos, (VECTOR*)g_MagicColumnMat.t, &g_MagicColumnWork->flag);
    SetRotMatrix(&g_MagicColumnMat);
    SetTransMatrix(&g_MagicColumnMat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicColumnModel, g_cDb->ot, 12, g_BattlePrim);
    SetRotMatrix(&g_MagicColumnCoreMat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicColumnCoreModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
