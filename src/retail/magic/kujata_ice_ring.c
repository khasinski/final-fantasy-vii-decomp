//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} KujataIceRingEffect;

extern KujataIceRingEffect g_BattleEffectSlots[];

void MagicDrawIceRing(void) {
    KujataIceRingEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s16 alpha;

    if (frame < 25) {
        alpha = 0x1000 - MagicEaseZero((frame << 12) / 25, -0x180);
    } else {
        slot->state = -1;
        return;
    }

    CompMatrix(&g_MagicView, &g_MagicIceRingBase, &g_MagicRingWork->view);
    g_MagicRingWork->rot.vx = 0;
    g_MagicRingWork->rot.vy = 0;
    g_MagicRingWork->rot.vz = 0;
    RotMatrixYXZ(&g_MagicRingWork->rot, &g_MagicRingWork->rotMat);
    g_BattlePrim =
        MagicDrawRingModel(&g_MagicIceRingModel, g_cDb->ot, 12, g_BattlePrim, g_MagicIceRingPlaces, alpha,
                           &g_MagicRingWork->view, &g_MagicRingWork->rotMat, &g_MagicIceRingSprite);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
