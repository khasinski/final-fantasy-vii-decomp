//! PSYQ=3.3 CC1=2.6.3
#include "alex.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} AlexPoolEffect;

extern AlexPoolEffect g_BattleEffectSlots[];

AlexSubSlot* MagicSubAlloc200(void (*fn)(void*)) {
    s32 i;

    for (i = 0; i < 200; i++) {
        if (g_MagicSubFuncs200[i] == NULL) {
            g_MagicSubFuncs200[i] = fn;
            g_MagicSubSlots200[i].state = 0;
            g_MagicSubSlots200[i].frame = 0;
            return &g_MagicSubSlots200[i];
        }
    }
    return NULL;
}

void MagicUpdateSubEffects200(void) {
    AlexPoolEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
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
        slot->state = -1;
    }
}
