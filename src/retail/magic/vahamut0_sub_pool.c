//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

// Frees all parts of the pool.
void MagicClearSubEffects(void) {
    s32 i;

    for (i = 0; i < MAX_SUB_EFFECTS; i++) {
        g_MagicSubFuncs[i] = NULL;
    }
}

// Gives a free part of the pool to "fn", or NULL.
Vahamut0Effect* MagicSubEffectAlloc(void (*fn)(void*)) {
    s32 i;

    for (i = 0; i < MAX_SUB_EFFECTS; i++) {
        if (g_MagicSubFuncs[i] == NULL) {
            g_MagicSubFuncs[i] = fn;
            g_MagicSubSlots[i].startFrame = 0;
            g_MagicSubSlots[i].frame = 0;
            return &g_MagicSubSlots[i];
        }
    }
    return NULL;
}

// Runs all parts of the pool. Ends when none is left and no other part of the effect runs.
void MagicUpdateSubEffects(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;
    s32 active = 0;
    s32 i;

    for (i = 0; i < MAX_SUB_EFFECTS; i++) {
        if (g_MagicSubFuncs[i] != NULL) {
            g_MagicSubFuncs[i](&g_MagicSubSlots[i]);
            if (g_MagicSubSlots[i].startFrame == EFFECT_DONE) {
                g_MagicSubFuncs[i] = NULL;
            } else {
                active++;
            }
        }
    }
    if (active == 0 && g_BattleEffectCount < 2) {
        effect->startFrame = EFFECT_DONE;
    }
}
