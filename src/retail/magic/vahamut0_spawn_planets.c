//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0PlanetSpawnEffect;

extern Vahamut0PlanetSpawnEffect g_BattleEffectSlots[];

void MagicSpawnPlanets(void) {
    Vahamut0PlanetSpawnEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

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
            slot->state = -1;
        }
        slot->frame++;
    }
}
