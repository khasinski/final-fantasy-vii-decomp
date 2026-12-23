//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

extern KujataEffect g_BattleEffectSlots[];

// The crystal turns into place (15 frames), stands (20) and bursts (20).
void MagicDrawCrystal(void) {
    KujataEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;
    s32 t;
    s32 eased;
    s32 fade;

    CompMatrix(&g_MagicView, &g_MagicIceRingBase, &g_MagicCrystalWork->view);
    frame = slot->frame;
    if (frame < 15) {
        t = (frame << 12) / 15;
        eased = 0x1000 - MagicEaseCamera(t, -0x2FF);
        if (t < 0x800) {
            fade = 0x800 - t;
        } else {
            fade = 0;
        }
        if (t >= 0xC00) {
            g_MagicCrystalWork->rot.vx = g_MagicCrystalWork->rot.vy = g_MagicCrystalWork->rot.vz = 0;
        } else {
            g_MagicCrystalWork->rot.vx = 0;
            g_MagicCrystalWork->rot.vy = 0x800 - (t << 12) / 0xC00;
            g_MagicCrystalWork->rot.vz = 0;
        }
        RotMatrixYXZ(&g_MagicCrystalWork->rot, &g_MagicCrystalWork->rotMat);
        g_MagicCrystalWork->scale.vx = g_MagicCrystalWork->scale.vy = g_MagicCrystalWork->scale.vz = 0x1000;
        ScaleMatrix(&g_MagicCrystalWork->rotMat, &g_MagicCrystalWork->scale);
        g_BattlePrim = MagicAddBurstingShards(&g_MagicIceRingModel, g_cDb->ot, 12, g_BattlePrim, g_MagicShardPlaces,
                                              (KujataShardUv*)g_MagicShardUvs, eased, fade, &g_MagicCrystalWork->view,
                                              &g_MagicCrystalWork->rotMat);
    } else {
        frame -= 15;
        if (frame < 20) {
            SetRotMatrix(&g_MagicCrystalWork->view);
            SetTransMatrix(&g_MagicCrystalWork->view);
            g_BattlePrim = BattleModelAddPrims(&g_MagicIceRingModel, g_cDb->ot, 12, g_BattlePrim);
        } else {
            frame -= 20;
            if (frame < 20) {
                t = (frame << 12) / 20;
                eased = MagicEaseCamera(t, 0x2FF);
                if (t < 0x800) {
                    fade = 0;
                } else {
                    fade = (t - 0x800) * 2;
                }
                g_MagicCrystalWork->rot.vx = t;
                g_MagicCrystalWork->rot.vy = (t * 0x2000) >> 12;
                g_MagicCrystalWork->rot.vz = 0;
                RotMatrixYXZ(&g_MagicCrystalWork->rot, &g_MagicCrystalWork->rotMat);
                g_MagicCrystalWork->scale.vx = g_MagicCrystalWork->scale.vy = g_MagicCrystalWork->scale.vz =
                    0x1000 + ((fade * -0x800) >> 12);
                ScaleMatrix(&g_MagicCrystalWork->rotMat, &g_MagicCrystalWork->scale);
                g_BattlePrim = MagicAddGlintingShards(&g_MagicIceRingModel, g_cDb->ot, 12, g_BattlePrim,
                                                      g_MagicShardBurst, eased, fade, &g_MagicCrystalWork->view,
                                                      &g_MagicCrystalWork->rotMat);
            } else {
                slot->state = -1;
                return;
            }
        }
    }
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
