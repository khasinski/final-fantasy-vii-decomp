//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0PoolEffect;

extern Vahamut0PoolEffect g_BattleEffectSlots[];

void MagicClearSubEffects(void) {
    s32 i;

    for (i = 0; i < 500; i++) {
        g_MagicSubFuncs[i] = NULL;
    }
}

Vahamut0SubSlot* MagicSubEffectAlloc(void (*fn)(void*)) {
    s32 i;

    for (i = 0; i < 500; i++) {
        if (g_MagicSubFuncs[i] == NULL) {
            g_MagicSubFuncs[i] = fn;
            g_MagicSubSlots[i].state = 0;
            g_MagicSubSlots[i].frame = 0;
            return &g_MagicSubSlots[i];
        }
    }
    return NULL;
}

void MagicUpdateSubEffects(void) {
    Vahamut0PoolEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 active = 0;
    s32 i;

    for (i = 0; i < 500; i++) {
        if (g_MagicSubFuncs[i] != NULL) {
            g_MagicSubFuncs[i](&g_MagicSubSlots[i]);
            if (g_MagicSubSlots[i].state == -1) {
                g_MagicSubFuncs[i] = NULL;
            } else {
                active++;
            }
        }
    }
    if (active == 0 && g_BattleEffectCount < 2) {
        slot->state = -1;
    }
}
