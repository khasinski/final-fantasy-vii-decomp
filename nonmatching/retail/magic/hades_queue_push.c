//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct HadesQueue {
    s32 head;
    s32 tail;
    s32 count;
    s32 capacity;
    s32 lastIndex;
    s32 items[1];
} HadesQueue;

void MagicHadesQueuePush(HadesQueue* q, s32 value) {
    s32 head = q->head;
    s32 tail = q->tail;
    s32 count = q->count;
    s32 capacity = q->capacity;

    q->items[head] = value;
    q->lastIndex = head;
    head++;
    if (head >= capacity) {
        head = 0;
    }
    count++;
    if (count >= capacity) {
        count = capacity;
    }
    if (head == tail) {
        tail++;
        if (tail >= capacity) {
            tail = 0;
        }
        count--;
    }

    q->head = head;
    q->tail = tail;
    q->count = count;
    q->capacity = capacity;
}
