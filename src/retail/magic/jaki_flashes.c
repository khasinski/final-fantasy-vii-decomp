//! PSYQ=3.3 CC1=2.6.3
#include "jaki.h"

// The sounds, and the screen turns white twice: at once, then back to normal in 5 and in 10 frames.
void MagicUpdateFlashes(void) {
    MagicJakiEffect* effect = CURRENT_EFFECT;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargets), 0x241);
    }
    if (effect->frame == 25) {
        BattleFixedPointRampInit(1);
        BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, 0x189);
    } else if (effect->frame == 26) {
        BattleFixedPointRampReconfigure(5);
    } else if (effect->frame == 30) {
        BattleFixedPointRampInit(1);
        BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, 0x189);
    } else if (effect->frame == 31) {
        BattleFixedPointRampReconfigure(10);
    }
    if (effect->frame == ATTACK_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
