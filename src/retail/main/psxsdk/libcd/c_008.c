//! PSYQ=3.5
//! GUIDE: PSYQ=4.0
#include "libcd_private.h"
#include "cd_registers.h"

// Free `count` sectors of the ring, the id and type of each header are cleared in one write.
int init_ring_status(s32 start, u32 count) {
    s32 i;

    for (i = 0; i < count; i++) {
        *(u_long*)RING_HEADER(i + start) = RING_FREE;
    }
}
