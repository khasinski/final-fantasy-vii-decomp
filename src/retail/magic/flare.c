//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"

extern EffectSlot g_BattleEffectSlots[];
extern s16 g_MagicFlareLevel;

#ifndef FLARE_COLOR
#define FLARE_COLOR g_MagicFlareLevel, g_MagicFlareLevel >> 1, 0
#endif

// Full-screen glow: brightens for 16 frames and fades over the last 15 of 50.
void MagicDrawFlare(void) {
    EffectSlot* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_BattlePrim = BattleAddScreenFlash(FLARE_COLOR);
    if (!g_BattlePaused) {
        if (effect->frame < 16) {
            g_MagicFlareLevel += 15;
        }
        if (effect->frame >= 35) {
            g_MagicFlareLevel -= 15;
        }
        if (++effect->frame == 50) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
