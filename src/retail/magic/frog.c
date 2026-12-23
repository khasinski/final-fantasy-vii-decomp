//! PSYQ=3.3 CC1=2.6.3
#include "frog.h"

extern ModelRenderDesc g_MagicCloud;
extern SVECTOR g_MagicCloudAngles;

// A cloud that grows and fades to black.
void MagicDrawCloud(void) {
    MATRIX transform;
    MATRIX rotation;
    s32 flag;
    MagicFrogEffect* effect = CURRENT_EFFECT;
    s16 i;

    for (i = 0; i < 3; i++) {
        transform.m[0][i] = transform.m[1][i] = transform.m[2][i] = 0;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)transform.t, &flag);
    transform.m[0][0] = transform.m[1][1] = transform.m[2][2] = effect->frame * 1000 + 0x400;
    RotMatrixYXZ(&g_MagicCloudAngles, &rotation);
    MulMatrix(&transform, &rotation);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    SetFarColor(0, 0, 0);
    g_MagicCloud.color = effect->frame * 0x100;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCloud, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
