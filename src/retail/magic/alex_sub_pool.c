//! PSYQ=3.3 CC1=2.6.3
#include "alex.h"

// A second list of effects beside that of the battle, for the many pieces of smoke.
void MagicClearSubEffects(void) {
    s32 i;

    for (i = 0; i < SUB_EFFECT_COUNT; i++) {
        g_MagicSubFuncs[i] = NULL;
    }
}

AlexSubSlot* MagicNewSubEffect(void (*update)()) {
    s32 i;

    for (i = 0; i < SUB_EFFECT_COUNT; i++) {
        if (g_MagicSubFuncs[i] == NULL) {
            g_MagicSubFuncs[i] = update;
            g_MagicSubSlots[i].state = 0;
            g_MagicSubSlots[i].frame = 0;
            return &g_MagicSubSlots[i];
        }
    }
    return NULL;
}

void MagicUpdateSubEffects(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    s32 active = 0;
    s32 i;

    for (i = 0; i < SUB_EFFECT_COUNT; i++) {
        if (g_MagicSubFuncs[i] != NULL) {
            g_MagicSubFuncs[i](&g_MagicSubSlots[i]);
            if (g_MagicSubSlots[i].state == EFFECT_DONE) {
                g_MagicSubFuncs[i] = NULL;
            } else {
                active++;
            }
        }
    }
    if (active == 0 && g_BattleEffectCount < 2) {
        effect->state = EFFECT_DONE;
    }
}
