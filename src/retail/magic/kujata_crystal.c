//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

// The lightning strikes and sways for 45 frames, then it breaks up and the pieces gather to the crystal.
void MagicGatherCrystal(void) {
    KujataEffect* slot = CURRENT_EFFECT;
    s32 frame = slot->frame;
    s32 t;
    s32 fade;
    s32 eased;

    if (frame < 45) {
        if (!g_BattlePaused) {
            MagicMoveLightningNodes();
        }
        MagicDrawLightningNodes();
    } else {
        frame -= 45;
        if (frame < 15) {
            if (frame == 0) {
                MagicStartGatheringShards();
            }
            t = (frame << 12) / 15;
            eased = MagicEaseCamera(t, 0x3C0);
            fade = t < 0x800 ? 0 : t - 0x800;
            CompMatrix(&g_MagicView, &g_MagicCrystalBase, &g_MagicGatherWork->view);
            g_MagicGatherWork->rot.vx = 0;
            g_MagicGatherWork->rot.vy = t;
            g_MagicGatherWork->rot.vz = 0;
            RotMatrixYXZ(&g_MagicGatherWork->rot, &g_MagicGatherWork->rotMat);
            g_MagicGatherWork->scale.vx = g_MagicGatherWork->scale.vy = g_MagicGatherWork->scale.vz = 0x1000;
            ScaleMatrix(&g_MagicGatherWork->rotMat, &g_MagicGatherWork->scale);
            g_BattlePrim = MagicAddGatheringShards(&g_MagicCrystalModel, g_CurrentDb->ot, 12, g_BattlePrim,
                                                   g_MagicShardOrigins, g_MagicShardPlaces, g_MagicShardUvs, eased,
                                                   fade, &g_MagicGatherWork->view, &g_MagicGatherWork->rotMat);
        } else {
            slot->state = EFFECT_DONE;
            return;
        }
    }
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
