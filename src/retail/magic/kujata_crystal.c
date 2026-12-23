//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

extern KujataEffect g_BattleEffectSlots[];

// The meteors fall for 45 frames, then their trails break up and gather to the crystal.
void MagicGatherCrystal(void) {
    KujataEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 t;
    s32 fade;
    s32 eased;

    if (frame < 45) {
        if (!g_BattlePaused) {
            MagicMoveMeteorNodes();
        }
        MagicDrawMeteorNodes();
    } else {
        frame -= 45;
        if (frame < 15) {
            if (frame == 0) {
                MagicStartGatheringShards();
            }
            t = (frame << 12) / 15;
            eased = MagicEaseCamera(t, 0x3C0);
            fade = t < 0x800 ? 0 : t - 0x800;
            CompMatrix(&g_MagicView, &g_MagicIceRingBase, &g_MagicGatherWork->view);
            g_MagicGatherWork->rot.vx = 0;
            g_MagicGatherWork->rot.vy = t;
            g_MagicGatherWork->rot.vz = 0;
            RotMatrixYXZ(&g_MagicGatherWork->rot, &g_MagicGatherWork->rotMat);
            g_MagicGatherWork->scale.vx = g_MagicGatherWork->scale.vy = g_MagicGatherWork->scale.vz = 0x1000;
            ScaleMatrix(&g_MagicGatherWork->rotMat, &g_MagicGatherWork->scale);
            g_BattlePrim = MagicAddGatheringShards(
                &g_MagicIceRingModel, g_cDb->ot, 12, g_BattlePrim, g_MagicShardOrigins, g_MagicShardPlaces,
                (KujataShardUv*)g_MagicShardUvs, eased, fade, &g_MagicGatherWork->view, &g_MagicGatherWork->rotMat);
        } else {
            slot->state = -1;
            return;
        }
    }
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
