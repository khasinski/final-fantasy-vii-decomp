//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"

void MagicDrawFlareOverlay(void) {
    Vahamut2Effect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 t;

    if (frame < 10) {
        g_MagicOverlayMat.m[0][0] = g_MagicOverlayMat.m[2][1] = 0xF00;
        g_MagicOverlayMat.m[1][2] = -2000;
    } else {
        frame -= 10;
        if (frame < 90) {
            t = (frame << 12) / 90;
            g_MagicOverlayMat.m[0][0] = g_MagicOverlayMat.m[2][1] = ((t * 0x780) >> 12) + 0xF00;
            g_MagicOverlayMat.m[1][2] = -(((t * 1000) >> 12) + 2000);
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    SetRotMatrix(&g_MagicOverlayMat);
    SetTransMatrix(&g_MagicOverlayMat);
    BattleAddDrawModePrim((u_long*)&g_cDb->otFront[1], BLEND_ADD);
    g_BattlePrim = BattleModelAddPrims(&g_MagicOverlayModel, &g_cDb->otFront[1], 0, g_BattlePrim);
    BattleAddDrawModePrim((u_long*)&g_cDb->otFront[1], BLEND_SUBTRACT);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
