//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"

extern TuponEffect g_BattleEffectSlots[];

// Frees all particles.
void MagicResetSubFuncs300(void) {
    s32 i;

    for (i = 0; i < PARTICLE_COUNT; i++) {
        g_MagicSubFuncs300[i] = NULL;
    }
}

// Gives a free particle to "fn", or NULL.
MagicSubSlot28* MagicSubAlloc300(void (*fn)(void*)) {
    s32 i;

    for (i = 0; i < PARTICLE_COUNT; i++) {
        if (g_MagicSubFuncs300[i] == NULL) {
            g_MagicSubFuncs300[i] = fn;
            g_MagicSubSlots300[i].startFrame = 0;
            g_MagicSubSlots300[i].frame = 0;
            return &g_MagicSubSlots300[i];
        }
    }
    return NULL;
}

// Runs all particles. Ends when none is left and no other part of the effect runs.
void MagicUpdateParticles(void) {
    TuponEffect* effect = CURRENT_EFFECT;
    s32 count;
    s32 i;

    count = 0;
    for (i = 0; i < PARTICLE_COUNT; i++) {
        if (g_MagicSubFuncs300[i] != 0) {
            g_MagicSubFuncs300[i](&g_MagicSubSlots300[i]);
            if (g_MagicSubSlots300[i].startFrame == EFFECT_DONE) {
                g_MagicSubFuncs300[i] = 0;
            } else {
                count++;
            }
        }
    }
    if (count == 0 && g_BattleEffectCount < 2) {
        effect->startFrame = EFFECT_DONE;
    }
}
