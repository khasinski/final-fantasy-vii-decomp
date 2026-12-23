//! PSYQ=3.3 CC1=2.6.3
#include "debucho.h"

extern ModelRenderDesc g_MagicRing;
extern MATRIX g_MagicRingMatrix;
extern MATRIX* g_MagicRingView;

void MagicDrawRing(void) {
    MagicDebuchoEffect* effect = CURRENT_EFFECT;
    s32 frame;

    frame = effect->frame;
    if (frame < 10) {
        g_MagicRing.color = 0;
    } else {
        frame -= 10;
        if (frame >= 5) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        g_MagicRing.color = (frame << 12) / 5;
    }
    frame = (effect->frame << 12) / 15;
    g_MagicRingMatrix.m[0][0] = g_MagicRingMatrix.m[1][1] = g_MagicRingMatrix.m[2][2] =
        ((frame * 0x5000) >> 12) + 0x1000;
    CompMatrix(&g_MagicView, &g_MagicRingMatrix, g_MagicRingView);
    SetRotMatrix(g_MagicRingView);
    SetTransMatrix(g_MagicRingView);
    g_BattlePrim = BattleModelAddPrims(&g_MagicRing, &g_cDb->ot[0xFFF], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
