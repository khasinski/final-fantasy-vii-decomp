//! PSYQ=3.5
#include "libcd_private.h"
#include "cd_registers.h"

// Count the free sectors of the ring and the ones that wait for StGetNext.
void StRingStatus(short* free, short* filled) {
    s32 i = StRingSize;
    StHEADER* header;

    *free = 0;
    *filled = StRingIdx1 - StRingIdx3;
    if (*filled < 0) {
        // The writer is at the start of the ring again: only count up to the end mark.
        for (i--; i >= 0; i--) {
            header = &StRingAddr[i];
            if (header->id == RING_END) {
                break;
            }
        }
        i++;
        *filled += i;
    }
    for (i--; i >= 0; i--) {
        header = &StRingAddr[i];
        if (header->id == RING_FREE) {
            (*free)++;
        }
    }
}
