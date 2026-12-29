//! PSYQ=3.5
//! GUIDE: PSYQ=4.0
#include "libcd_private.h"
#include "cd_registers.h"

CdlLOC previous_frame_location;
s32 next_frameid;

void data_ready_callback(void) {
    StHEADER* ptr = &StRingAddr[StRingIdx2];
    do {
    } while (0);

    ptr->id = RING_READY;
    previous_frame_location = ptr->loc;
    next_frameid = ptr->frameCount;
    StRingIdx2 = StRingIdx1;
    if (StFunc1 != NULL) {
        StFunc1();
    }
    StFinalSector = 0;
}

s32 StGetBackloc(CdlLOC* loc) {
    if (StMode) {
        return -1;
    }
    CdIntToPos(CdPosToInt(&previous_frame_location) + 1, loc);
    return next_frameid;
}
