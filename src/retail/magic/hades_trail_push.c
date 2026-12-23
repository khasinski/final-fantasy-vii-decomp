//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

// Adds the newest point of a trail. When the buffer is full, the oldest one makes room.
void MagicPushTrailPoint(HadesRingBuf* trail, SVECTOR* point) {
    s32 tail = trail->tail;
    s32 last = trail->head;
    s32 count = trail->count;
    s32 head;
    s32 capacity;

    trail->lastHead = last;
    head = last;
    capacity = trail->capacity;
    trail->entries[head++] = point;
    count++;
    if (head >= capacity) {
        head = 0;
    }
    if (count >= capacity) {
        count = capacity;
    }
    if (head == tail) {
        tail++;
        count--;
        if (tail >= capacity) {
            tail = 0;
        }
    }
    trail->head = head;
    trail->tail = tail;
    trail->count = count;
    trail->capacity = capacity;
}
