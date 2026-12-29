//! PSYQ=3.5
//! GUIDE: PSYQ=4.0
#include "libcd_private.h"
#include "cd_registers.h"

// Give the sectors of a frame back to the ring. `base` is the address that StGetNext returned.
u_long StFreeRing(u_long* base) {
    s32 start = (base - (u_long*)&StRingAddr[StRingSize]) / SECTOR_WORDS;
    s32 i;
    StHEADER* header = &StRingAddr[start];
    s16 nSectors = header->nSectors;

    if ((s16)header->id != RING_LOCKED) {
        return 1;
    }
    for (i = 0; i < nSectors; i++) {
        *(RingId*)RING_HEADER(i + start) = RING_FREE;
    }
    StRingIdx3 = i + start;
    return 0;
}
