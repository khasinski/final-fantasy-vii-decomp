//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"

MagicSubSlot28* MagicSubAlloc300(void (*fn)(void*)) {
    s32 i;

    for (i = 0; i < 300; i++) {
        if (g_MagicSubFuncs300[i] == NULL) {
            g_MagicSubFuncs300[i] = fn;
            g_MagicSubSlots300[i].startFrame = 0;
            g_MagicSubSlots300[i].frame = 0;
            return &g_MagicSubSlots300[i];
        }
    }
    return NULL;
}
