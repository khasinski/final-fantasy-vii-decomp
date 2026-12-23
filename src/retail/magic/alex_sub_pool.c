//! PSYQ=3.3 CC1=2.6.3
#include "alex.h"

void MagicSubReset200(void) {
    s32 i;

    for (i = 0; i < 200; i++) {
        g_MagicSubFuncs200[i] = NULL;
    }
}

AlexSubSlot* MagicSubAlloc200(void (*update)()) {
    s32 i;

    for (i = 0; i < 200; i++) {
        if (g_MagicSubFuncs200[i] == NULL) {
            g_MagicSubFuncs200[i] = update;
            g_MagicSubSlots200[i].state = 0;
            g_MagicSubSlots200[i].frame = 0;
            return &g_MagicSubSlots200[i];
        }
    }
    return NULL;
}

void MagicUpdateSubEffects200(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    s32 active = 0;
    s32 i;

    for (i = 0; i < 200; i++) {
        if (g_MagicSubFuncs200[i] != NULL) {
            g_MagicSubFuncs200[i](&g_MagicSubSlots200[i]);
            if (g_MagicSubSlots200[i].state == -1) {
                g_MagicSubFuncs200[i] = NULL;
            } else {
                active++;
            }
        }
    }
    if (active == 0 && g_BattleEffectCount < 2) {
        effect->startFrame = EFFECT_DONE;
    }
}
