//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

void MagicClearSubEffects(void) {
    s32 i;

    for (i = 0; i < MAX_SUB_EFFECTS; i++) {
        g_MagicSubFuncs[i] = NULL;
    }
}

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
