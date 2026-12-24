//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

void MagicDrawIceRing(void) {
    KujataEffect* slot = CURRENT_EFFECT;
    s32 frame = slot->frame;
    s16 t; // how far the sprites still are from the middle

    if (frame < 25) {
        t = 0x1000 - MagicEaseCamera((frame << 12) / 25, -0x180);
    } else {
        slot->state = EFFECT_DONE;
        return;
    }

    CompMatrix(&g_MagicView, &g_MagicIceRingBase, &g_MagicRingWork->view);
    g_MagicRingWork->rot.vx = 0;
    g_MagicRingWork->rot.vy = 0;
    g_MagicRingWork->rot.vz = 0;
    RotMatrixYXZ(&g_MagicRingWork->rot, &g_MagicRingWork->rotMat);
    g_BattlePrim =
        MagicDrawRingModel(&g_MagicIceRingModel, g_cDb->ot, 12, g_BattlePrim, g_MagicShardBurst, t,
                           &g_MagicRingWork->view, &g_MagicRingWork->rotMat, &g_MagicIceRingSprite);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
