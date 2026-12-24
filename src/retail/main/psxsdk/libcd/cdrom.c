//! PSYQ=3.5
#include "libcd_private.h"
#include "cd_registers.h"

void StSetRing(u_long* ring_addr, u_long ring_size) {
    StRingAddr = (StHEADER*)ring_addr;
    StRingSize = ring_size;
    StClearRing();
}
