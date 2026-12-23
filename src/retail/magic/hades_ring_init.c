//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

void MagicInitRingBufs(void) {
    s32 i;
    s32 j;

    for (i = 0; i < 32; i++) {
        g_MagicRingBufs[i].head = g_MagicRingBufs[i].tail = g_MagicRingBufs[i].count = g_MagicRingBufs[i].capacity = 0;
        g_MagicRingBufs[i].lastHead = -1;
        for (j = 63; j >= 0; j--) {
            g_MagicRingBufs[i].entries[j] = 0;
        }
    }
}
