//! PSYQ=3.3 CC1=2.6.3
#include "alex.h"

extern s32 g_MagicShakeY;
extern s32 g_MagicShakeZ;

// Shakes the camera up and down, then to and fro, then up and down until it fades away.
void MagicShakeCamera(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    s32 frame;

    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    g_MagicShakeZ = 0;
    g_MagicShakeY = 0;
    if (frame < 40) {
        g_MagicShakeY = 50;
    } else {
        frame -= 40;
        if (frame < 30) {
            g_MagicShakeZ = 50;
        } else {
            frame -= 30;
            if (frame < 10) {
                g_MagicShakeY = ((0x1000 - (frame << 12) / 10) * 50) >> 12;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    if (effect->frame & 1) {
        g_BattleCameraPos.vy += g_MagicShakeY;
        g_BattleCameraTarget.vy += g_MagicShakeY;
        g_BattleCameraPos.vz += g_MagicShakeZ;
        g_BattleCameraTarget.vz += g_MagicShakeZ;
    } else {
        g_BattleCameraPos.vy -= g_MagicShakeY;
        g_BattleCameraTarget.vy -= g_MagicShakeY;
        g_BattleCameraPos.vz -= g_MagicShakeZ;
        g_BattleCameraTarget.vz -= g_MagicShakeZ;
    }
    effect->frame++;
}
