//! PSYQ=3.3 CC1=2.6.3
#include "debucho.h"

extern ModelRenderDesc g_MagicShadow;
extern MATRIX g_MagicShadowMatrix;
extern MATRIX* g_MagicShadowView;

// The shadow of what is falling: it spreads and darkens, then fades after the fall.
void MagicDrawShadow(void) {
    MagicDebuchoEffect* effect = CURRENT_EFFECT;
    s32 frame;

    frame = effect->frame;
    if (frame < 45) {
        frame = (frame << 12) / 45;
        g_MagicShadowMatrix.m[0][0] = g_MagicShadowMatrix.m[2][2] = ((frame * 0x6000) >> 12) + 0x1000;
        g_MagicShadow.color = 0x1000 - frame;
    } else if ((frame -= 45) < 30) {
        g_MagicShadowMatrix.m[0][0] = g_MagicShadowMatrix.m[2][2] = 0x6000;
        g_MagicShadow.color = 0;
    } else if ((frame -= 30) < 15) {
        g_MagicShadowMatrix.m[0][0] = g_MagicShadowMatrix.m[2][2] = 0x6000;
        frame = (frame << 12) / 15;
        g_MagicShadow.color = frame;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    CompMatrix(&g_MagicView, &g_MagicShadowMatrix, g_MagicShadowView);
    SetRotMatrix(g_MagicShadowView);
    SetTransMatrix(g_MagicShadowView);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicShadow, (u_long*)g_cDb->otShadow, 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
