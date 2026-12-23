//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct SatanQueue {
    s32 head;
    s32 tail;
    s32 count;
    s32 items[8];
} SatanQueue;

void MagicSatanQueuePush(SatanQueue* q, s32 value) {
    s32 head = q->head;
    s32 tail = q->tail;
    s32 count = q->count;

    q->items[head] = value;
    count++;
    if (count >= 8) {
        count = 8;
    }
    head++;
    if (head >= 8) {
        head = 0;
    }
    if (head == tail) {
        count--;
        if (count < 0) {
            count = 0;
        }
        tail++;
        if (tail >= 8) {
            tail = 0;
        }
    }

    q->head = head;
    q->tail = tail;
    q->count = count;
}
