//! PSYQ=3.5
#include "libcd_private.h"
#include "cd_registers.h"

void StSetMask(u_long mask, u_long start, u_long end) {
    StSTART_FLAG = mask;
    StStartFrame = start;
    StEndFrame = end;
}
