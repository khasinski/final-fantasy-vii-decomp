//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"

void MagicInitSatanQueues(void) {
    s32 i;
    s32 j;

    for (i = 0; i < SATAN_SPIRITS; i++) {
        g_MagicQueues[i].head = g_MagicQueues[i].tail = g_MagicQueues[i].count = 0;
        for (j = 0; j < SATAN_TRAIL_LENGTH; j++) {
            g_MagicQueues[i].items[j] = 0;
        }
    }
}
