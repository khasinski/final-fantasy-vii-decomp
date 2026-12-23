//! PSYQ=3.3 CC1=2.6.3
#include "nanntoka.h"

void MagicDrawFlash(void) {
    MagicSceneEffect* effect = &CURRENT_EFFECT->scene;

    MagicAddPieces((MagicSceneWork*)0x1F800000);
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
