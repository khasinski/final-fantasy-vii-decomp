//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0DomeEffect;

extern Vahamut0DomeEffect g_BattleEffectSlots[];

// The dome of the blast, drawn twice, the second time a little smaller.
void MagicDrawDome(void) {
    MATRIX mat = {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {0, 0, 0}};
    Vahamut0DomeEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;

    if (slot->frame == 0) {
        g_MagicDomeModel.model = (s32*)FILE_PART(g_MagicFile, 1);
    }

    frame = slot->frame;
    if (frame < 89) {
        mat.m[0][0] = mat.m[1][1] = mat.m[2][2] = (MagicEaseZero((frame << 12) / 89, -0x280) * 0x2000) >> 12;
    } else {
        slot->state = -1;
        return;
    }

    CompMatrix(&g_MagicView, &mat, &g_MagicDomeWork->mat);
    SetRotMatrix(&g_MagicDomeWork->mat);
    SetTransMatrix(&g_MagicDomeWork->mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicDomeModel, g_cDb->ot, 12, g_BattlePrim);
    g_MagicDomeWork->scale.vx = g_MagicDomeWork->scale.vy = g_MagicDomeWork->scale.vz = 0xF00;
    ScaleMatrix(&g_MagicDomeWork->mat, &g_MagicDomeWork->scale);
    SetRotMatrix(&g_MagicDomeWork->mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicDomeModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
