//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR rotA;
    SVECTOR rotB;
    s16 pad14[6];
} Vahamut0CloudEffect;

extern Vahamut0CloudEffect g_BattleEffectSlots[];

#define CLOUD_A_SPIN 0
#define CLOUD_B_SPIN -4

// Draws the two turning shells of clouds. They fade out while the planets are in view.
void MagicDrawClouds(void) {
    Vahamut0CloudEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;

    if (frame < 110) {
        g_MagicCloudAModel.color = g_MagicCloudBModel.color = 0;
    } else {
        frame -= 110;
        if (frame < 90) {
            g_MagicCloudAModel.color = g_MagicCloudBModel.color = 0x1000;
        } else {
            frame -= 90;
            if (frame < 55) {
                g_MagicCloudAModel.color = g_MagicCloudBModel.color = 0x1000 - (frame << 12) / 55;
            } else {
                frame -= 55;
                if (frame < 295) {
                    g_MagicCloudAModel.color = g_MagicCloudBModel.color = 0;
                } else {
                    slot->state = -1;
                    return;
                }
            }
        }
    }

    RotMatrixYXZ(&slot->rotA, &g_MagicCloudWork->mat);
    g_MagicCloudWork->mat.t[0] = g_MagicCloudWork->mat.t[1] = g_MagicCloudWork->mat.t[2] = 0;
    ScaleMatrix(&g_MagicCloudWork->mat, &g_MagicCloudAScale);
    CompMatrix(&g_MagicView, &g_MagicCloudWork->mat, &g_MagicCloudWork->mat);
    SetRotMatrix(&g_MagicCloudWork->mat);
    SetTransMatrix(&g_MagicCloudWork->mat);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicCloudAModel, &g_cDb->ot[0xFFC], 0, g_BattlePrim);

    RotMatrixYXZ(&slot->rotB, &g_MagicCloudWork->mat);
    g_MagicCloudWork->mat.t[0] = g_MagicCloudWork->mat.t[1] = g_MagicCloudWork->mat.t[2] = 0;
    ScaleMatrix(&g_MagicCloudWork->mat, &g_MagicCloudBScale);
    CompMatrix(&g_MagicView, &g_MagicCloudWork->mat, &g_MagicCloudWork->mat);
    SetRotMatrix(&g_MagicCloudWork->mat);
    SetTransMatrix(&g_MagicCloudWork->mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicCloudBModel, &g_cDb->ot[0xFFB], 0, g_BattlePrim);

    if (!g_BattlePaused) {
        slot->frame++;
        slot->rotA.vy += CLOUD_A_SPIN;
        slot->rotB.vy += CLOUD_B_SPIN;
    }
}
