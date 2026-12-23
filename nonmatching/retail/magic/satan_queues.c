//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"

void MagicInitSatanQueues(void) {
    s32 i;
    s32 j;

    for (i = 0; i < 8; i++) {
        g_MagicQueues[i].head = g_MagicQueues[i].tail = g_MagicQueues[i].count = 0;
        for (j = 0; j < 8; j++) {
            g_MagicQueues[i].items[j] = 0;
        }
    }
}

void MagicPushSatanQueue(SatanQueue* q, s32 item) {
    q->items[q->head] = item;
    q->count++;
    if (q->count >= 8) {
        q->count = 8;
    }
    q->head++;
    if (q->head >= 8) {
        q->head = 0;
    }
    if (q->head == q->tail) {
        q->count--;
        if (q->count < 0) {
            q->count = 0;
        }
        q->tail++;
        if (q->tail >= 8) {
            q->tail = 0;
        }
    }
}

void MagicInitSatanRibbons(void) {
    s32 i;

    g_MagicRibbonCount = 0;
    for (i = 0; i < 8; i++) {
        g_MagicRibbons[i].flags = 0;
    }
}
