//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

void MagicDrawSphere(void) {
    KujataEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 t;
    s32 fade;
    s32 scale;

    if (frame < 0) {
        // A phase of no frames: the original has the division by zero.
        t = (frame << 12) / 0;
        fade = 0x1000 - t;
    } else {
        if (frame < 20) {
            fade = 0;
        } else {
            frame -= 20;
            if (frame >= 10) {
                slot->state = -1;
                return;
            }
            t = (frame << 12) / 10;
            fade = t;
        }
    }

    frame = slot->frame;
    if (frame < 30) {
        scale = (MagicEaseCamera((frame << 12) / 30, 0x2FF) * 0x1400) >> 12;
    } else {
        frame -= 30;
        if (frame < 0) {
            scale = 0x1400;
        }
    }

    SetFarColor(0, 0, 0);
    g_MagicBoltSpread = scale;
    g_MagicSphereWork->scale.vx = g_MagicSphereWork->scale.vy = g_MagicSphereWork->scale.vz = scale;

    CompMatrix(&g_MagicView, &g_MagicSphereMatA, &g_MagicSphereWork->mat);
    ScaleMatrix(&g_MagicSphereWork->mat, &g_MagicSphereWork->scale);
    g_MagicSphereModel.color = fade;
    SetRotMatrix(&g_MagicSphereWork->mat);
    SetTransMatrix(&g_MagicSphereWork->mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicSphereModel, g_cDb->ot, 12, g_BattlePrim);

    CompMatrix(&g_MagicView, &g_MagicSphereMatB, &g_MagicSphereWork->mat);
    ScaleMatrix(&g_MagicSphereWork->mat, &g_MagicSphereWork->scale);
    g_MagicSphereModel.color = fade / 2 + 0x800;
    SetRotMatrix(&g_MagicSphereWork->mat);
    SetTransMatrix(&g_MagicSphereWork->mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicSphereModel, g_cDb->ot, 12, g_BattlePrim);

    CompMatrix(&g_MagicView, &g_MagicSphereCoreMat, &g_MagicSphereWork->mat);
    ScaleMatrix(&g_MagicSphereWork->mat, &g_MagicSphereWork->scale);
    g_MagicSphereCoreModel.color = fade;
    SetRotMatrix(&g_MagicSphereWork->mat);
    SetTransMatrix(&g_MagicSphereWork->mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicSphereCoreModel, g_cDb->ot, 12, g_BattlePrim);

    if (!g_BattlePaused) {
        RotMatrixY(0x40, &g_MagicSphereMatA);
        RotMatrixY(-0x40, &g_MagicSphereMatB);
        slot->frame++;
    }
}
