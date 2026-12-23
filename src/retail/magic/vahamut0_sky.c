//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR rotA;
    SVECTOR rotB;
    s16 pad14[6];
} Vahamut0Clouds;

#define CLOUD_A_SPIN 0
#define CLOUD_B_SPIN -4

// Draws the two turning shells of clouds. They are hidden for 90 frames and fade in again while the planets pass.
void MagicDrawClouds(void) {
    Vahamut0Clouds* effect = (Vahamut0Clouds*)CURRENT_EFFECT;
    s32 frame = effect->frame;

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
                    effect->startFrame = EFFECT_DONE;
                    return;
                }
            }
        }
    }

    RotMatrixYXZ(&effect->rotA, &g_MagicCloudWork->mat);
    g_MagicCloudWork->mat.t[0] = g_MagicCloudWork->mat.t[1] = g_MagicCloudWork->mat.t[2] = 0;
    ScaleMatrix(&g_MagicCloudWork->mat, &g_MagicCloudAScale);
    CompMatrix(&g_MagicView, &g_MagicCloudWork->mat, &g_MagicCloudWork->mat);
    SetRotMatrix(&g_MagicCloudWork->mat);
    SetTransMatrix(&g_MagicCloudWork->mat);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicCloudAModel, &g_cDb->ot[0xFFC], 0, g_BattlePrim);

    RotMatrixYXZ(&effect->rotB, &g_MagicCloudWork->mat);
    g_MagicCloudWork->mat.t[0] = g_MagicCloudWork->mat.t[1] = g_MagicCloudWork->mat.t[2] = 0;
    ScaleMatrix(&g_MagicCloudWork->mat, &g_MagicCloudBScale);
    CompMatrix(&g_MagicView, &g_MagicCloudWork->mat, &g_MagicCloudWork->mat);
    SetRotMatrix(&g_MagicCloudWork->mat);
    SetTransMatrix(&g_MagicCloudWork->mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicCloudBModel, &g_cDb->ot[0xFFB], 0, g_BattlePrim);

    if (!g_BattlePaused) {
        effect->frame++;
        effect->rotA.vy += CLOUD_A_SPIN;
        effect->rotB.vy += CLOUD_B_SPIN;
    }
}

// The sky behind the stars; it turns with the camera but does not come nearer.
void MagicDrawSkyModel(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;

    MulMatrix0(&g_MagicView, &g_MagicSkyMat, g_MagicSkyWork);
    ScaleMatrixL(g_MagicSkyWork, &g_MagicSkyScale);
    SetRotMatrix(g_MagicSkyWork);
    SetTransMatrix(&g_MagicSkyMat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicSkyModel, &g_cDb->ot[0xFFF], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= SPACE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
