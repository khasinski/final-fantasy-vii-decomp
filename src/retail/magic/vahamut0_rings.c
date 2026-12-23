//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

// A ring in front of the mouth that shrinks to nothing.
void MagicUpdateRing(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 5) {
        frame = (frame << 12) / 5;
        g_MagicRingModel.color = 0x1000 - frame;
    } else {
        frame -= 5;
        if (frame < 5) {
            g_MagicRingModel.color = 0;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    g_MagicRingMat.m[0][0] = g_MagicRingMat.m[1][1] = g_MagicRingMat.m[2][2] =
        (-(MagicEaseCamera((effect->frame << 12) / 10, -0x2FF) << 12) >> 12) + 0x1000;
    CompMatrix(&VAHAMUT0_MOUTH_MATRIX, &g_MagicRingMat, g_MagicRingWork);
    SetRotMatrix(g_MagicRingWork);
    SetTransMatrix(g_MagicRingWork);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicRingModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Starts rings faster and faster, up to one in two frames. The count is in 1/256 rings.
void MagicSpawnRings(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;
    s32 t;

    if (!g_BattlePaused) {
        t = (effect->frame << 12) / 65;
        g_MagicRingAccum += 4 + ((t * 124) >> 12);
        while (g_MagicRingAccum >= 0x100) {
            BattleEffectRegister(MagicUpdateRing);
            g_MagicRingAccum -= 0x100;
        }
        effect->frame++;
        if (effect->frame >= 65) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
