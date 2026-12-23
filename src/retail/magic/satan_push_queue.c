//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"

// Adds a position to a trail and forgets the oldest one when the queue is full.
void MagicPushQueue(SatanQueue* queue, SVECTOR* item) {
    s32 head = queue->head;
    s32 tail = queue->tail;
    s32 count = queue->count;

    queue->items[head++] = item;
    count++;
    if (count >= SATAN_TRAIL_LENGTH) {
        count = SATAN_TRAIL_LENGTH;
    }
    if (head >= SATAN_TRAIL_LENGTH) {
        head = 0;
    }
    if (head == tail) {
        count--;
        if (count < 0) {
            count = 0;
        }
        tail++;
        if (tail >= SATAN_TRAIL_LENGTH) {
            tail = 0;
        }
    }
    queue->head = head;
    queue->tail = tail;
    queue->count = count;
}
