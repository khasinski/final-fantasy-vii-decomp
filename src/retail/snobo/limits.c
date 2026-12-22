//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

s32 SnowAboveThreshold(SnowRider* rider) {
#ifdef SNOW_SECOND_COURSE
    if (rider->airborneTicks) {
        return 0;
    }
#endif
    return rider->unk10 > 140 - ((rider->speed * rider->speed) >> 16);
}
