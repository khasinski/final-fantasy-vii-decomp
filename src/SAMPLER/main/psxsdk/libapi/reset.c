//! PSYQ=4.0 CC1=2.6.3
#include "../../../../retail/main/psxsdk/libapi/counter_private.h"

long ResetRCnt(unsigned long spec) {
    int i = spec & 0xFFFF;

    if (i >= COUNTERS) {
        return 0;
    }
    LIBAPI_COUNTER_timer[i].count = 0;
    return 1;
}
