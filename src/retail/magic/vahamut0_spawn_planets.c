//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

void MagicSpawnPlanets(void) {
    Vahamut0Effect* slot = CURRENT_EFFECT;

    if (!g_BattlePaused) {
        if (slot->frame == 0) {
            BattleEffectRegister(MagicDrawPlanetA);
            g_MagicPlanetStage++;
        }
        if (slot->frame == 6) {
            BattleEffectRegister(MagicDrawPlanetB);
            g_MagicPlanetStage++;
        }
        if (slot->frame == 23) {
            BattleEffectRegister(MagicDrawPlanetC);
            g_MagicPlanetStage++;
        }
        if (g_MagicPlanetStage >= 3) {
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}
