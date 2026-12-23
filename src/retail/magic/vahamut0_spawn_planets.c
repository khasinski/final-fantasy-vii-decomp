//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

void MagicSpawnPlanets(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            BattleEffectRegister(MagicDrawPlanetA);
            g_MagicPlanetStage++;
        }
        if (effect->frame == 6) {
            BattleEffectRegister(MagicDrawPlanetB);
            g_MagicPlanetStage++;
        }
        if (effect->frame == 23) {
            BattleEffectRegister(MagicDrawPlanetC);
            g_MagicPlanetStage++;
        }
        if (g_MagicPlanetStage >= 3) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}
