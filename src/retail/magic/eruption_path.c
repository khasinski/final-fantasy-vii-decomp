//! PSYQ=3.3 CC1=2.6.3

#include "eruption.h"

#ifndef ERUPTION_FRAMES
#define ERUPTION_FRAMES 70
#endif
#ifndef ERUPTION_FLASH_STEP
#define ERUPTION_FLASH_STEP 4
#endif

// Start the eruption, tint the screen while it lasts and hit the target near its end.
void MagicUpdatePath(void) {
    MagicEruptionEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
#ifdef ERUPTION_ALL
    s16 i;
#endif

#ifdef ERUPTION_FLASH
    g_BattlePrim = BattleAddScreenFlash(ERUPTION_FLASH(g_MagicFlashLevel));
#endif
    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            BattleEffectRegister(MagicDrawEruption);
        }
#ifdef ERUPTION_FLASH
        if (effect->frame < 16) {
            g_MagicFlashLevel += ERUPTION_FLASH_STEP;
        }
        if (effect->frame > ERUPTION_FRAMES - 16) {
            g_MagicFlashLevel -= ERUPTION_FLASH_STEP;
        }
#endif
        if (effect->frame == 60) {
#ifdef ERUPTION_ALL
            for (i = 0; i < 10; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    BattleQueueTargetImpact(i);
                }
            }
#else
            BattleQueueTargetImpact(effect->target);
#endif
        }
#ifdef ERUPTION_SHAKE
        g_BattleCameraTarget.vy += ERUPTION_SHAKE - effect->frame % 2 * (ERUPTION_SHAKE * 2);
#endif
        if (++effect->frame == ERUPTION_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
