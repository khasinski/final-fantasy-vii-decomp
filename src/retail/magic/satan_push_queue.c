//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"

// Adds an item and forgets the oldest one when the queue is full.
void MagicPushQueue(SatanQueue* queue, s32 item) {
    s32 head = queue->head;
    s32 tail = queue->tail;
    s32 count = queue->count;

    queue->items[head++] = item;
    count++;
    if (count >= 8) {
        count = 8;
    }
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
    queue->head = head;
    queue->tail = tail;
    queue->count = count;
}
