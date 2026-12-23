//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <libgte.h>
#include "trail.h"

// Adds a point and forgets the oldest one when the trail is full.
void MagicTrailPush(MagicTrail* trail, SVECTOR* point) {
    s32 read = trail->read;
    s32 last = trail->write;
    s32 count = trail->count;
    s32 write = last;
    s32 length;

    trail->previous = trail->last;
    length = trail->length;
    trail->points[write++] = point;
    trail->last = last;
    if (write >= length) {
        write = 0;
    }
    count++;
    if (count >= length) {
        count = length;
    }
    trail->write = write;
    if (write == read) {
        read++;
        count--;
        if (read >= length) {
            read = 0;
        }
    }
    trail->read = read;
    trail->count = count;
    trail->length = length;
}
