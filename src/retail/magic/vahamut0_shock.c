//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

// The shell of the explosion: grows for 30 frames and fades from the sixth on.
void MagicDrawShock(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 scale;

    if (frame < 5) {
        g_MagicShockModel.color = 0;
    } else {
        frame -= 5;
        if (frame < 25) {
            frame = (frame << 12) / 25;
            g_MagicShockModel.color = frame;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    frame = (effect->frame << 12) / 30;
    scale = (frame * 0x1800) >> 12;
    g_MagicShockWork->scale.vx = g_MagicShockWork->scale.vy = g_MagicShockWork->scale.vz = scale;
    RotMatrixYXZ(&g_MagicShockRot, &g_MagicShockWork->matrix);
    g_MagicShockWork->matrix.t[0] = 0;
    g_MagicShockWork->matrix.t[1] = -3536;
    g_MagicShockWork->matrix.t[2] = -3536;
    ScaleMatrix(&g_MagicShockWork->matrix, &g_MagicShockWork->scale);
    CompMatrix(&g_MagicView, &g_MagicShockWork->matrix, &g_MagicShockWork->matrix);
    SetRotMatrix(&g_MagicShockWork->matrix);
    SetTransMatrix(&g_MagicShockWork->matrix);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicShockModel, &g_cDb->ot[0xFF9], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// The larger shell behind it, added to the picture instead of drawn over it.
void MagicDrawShockGlow(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;
    s32 scale = (((effect->frame << 12) / 40) * 0x2000) >> 12;

    g_MagicShockGlowWork->scale.vx = g_MagicShockGlowWork->scale.vy = g_MagicShockGlowWork->scale.vz = scale;
    RotMatrixYXZ(&g_MagicShockGlowRot, &g_MagicShockGlowWork->matrix);
    g_MagicShockGlowWork->matrix.t[0] = 0;
    g_MagicShockGlowWork->matrix.t[1] = -3536;
    g_MagicShockGlowWork->matrix.t[2] = -3536;
    ScaleMatrix(&g_MagicShockGlowWork->matrix, &g_MagicShockGlowWork->scale);
    CompMatrix(&g_MagicView, &g_MagicShockGlowWork->matrix, &g_MagicShockGlowWork->matrix);
    SetRotMatrix(&g_MagicShockGlowWork->matrix);
    SetTransMatrix(&g_MagicShockGlowWork->matrix);
    SetFarColor(0, 0, 0);
    BattleAddDrawModePrim(&g_cDb->ot[0xFFA], BLEND_ADD);
    g_BattlePrim = BattleModelAddPrims(&g_MagicShockGlowModel, &g_cDb->ot[0xFFA], 0, g_BattlePrim);
    BattleAddDrawModePrim(&g_cDb->ot[0xFFA], BLEND_SUBTRACT);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= 40) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
