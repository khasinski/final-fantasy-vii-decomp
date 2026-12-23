//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define PARTICLE_COUNT 300

extern TuponEffect g_BattleEffectSlots[];

void MagicUpdateParticles(void) {
    TuponEffect* effect = CURRENT_EFFECT;
    s32 count;
    s32 i;

    count = 0;
    for (i = 0; i < PARTICLE_COUNT; i++) {
        if (g_MagicSubFuncs300[i] != 0) {
            g_MagicSubFuncs300[i](&g_MagicSubSlots300[i]);
            if (g_MagicSubSlots300[i].state == EFFECT_DONE) {
                g_MagicSubFuncs300[i] = 0;
            } else {
                count++;
            }
        }
    }
    if (count == 0 && g_BattleEffectCount < 2) {
        effect->state = EFFECT_DONE;
    }
}
