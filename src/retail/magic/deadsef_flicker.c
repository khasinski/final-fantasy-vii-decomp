//! PSYQ=3.3 CC1=2.6.3
#include "deadsef.h"

extern s16 g_MagicFlickerFrames[];

// The stage lights up twice at the listed frames.
void MagicUpdateFlicker(void) {
    MagicEffectSlot* effect = CURRENT_EFFECT;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            effect->startFrame = 0;
        }
        if (effect->frame == g_MagicFlickerFrames[effect->startFrame]) {
            BattleFixedPointRampInit(2);
        }
        if (effect->frame == g_MagicFlickerFrames[effect->startFrame] + 2) {
            BattleFixedPointRampReconfigure(6);
            effect->startFrame++;
            if (g_MagicFlickerFrames[effect->startFrame] == -1) {
                effect->startFrame = EFFECT_DONE;
            }
        }
        effect->frame++;
    }
}
