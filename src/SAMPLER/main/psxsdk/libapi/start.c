//! PSYQ=4.0 CC1=2.6.3 CPU=4000 SCHEDULE=second
#include "../../../../retail/main/psxsdk/libapi/counter_private.h"

// Only the second scheduling pass gives the Sampler's register load order.
// Counter 3 enables VBlank but still returns zero.
long StartRCnt(unsigned long spec) {
    int i = spec & 0xFFFF;

    LIBAPI_COUNTER_intc[1] |= LIBAPI_COUNTER_rcntmask[i];
    return i < COUNTERS;
}
