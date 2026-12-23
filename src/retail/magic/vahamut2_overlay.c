//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut2OverlayEffect;

extern Vahamut2OverlayEffect g_BattleEffectSlots[];

void MagicDrawFlareOverlay(void) {
    Vahamut2OverlayEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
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
            slot->state = -1;
            return;
        }
    }

    SetRotMatrix(&g_MagicOverlayMat);
    SetTransMatrix(&g_MagicOverlayMat);
    BattleAddDrawModePrim((u_long*)&g_cDb->otFront[1], 0x20);
    g_BattlePrim = BattleModelAddPrims(&g_MagicOverlayModel, &g_cDb->otFront[1], 0, g_BattlePrim);
    BattleAddDrawModePrim((u_long*)&g_cDb->otFront[1], 0x40);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
