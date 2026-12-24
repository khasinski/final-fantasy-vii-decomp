#ifndef RETAIL_SNOW_FALL_H
#define RETAIL_SNOW_FALL_H

#include "snow.h"

void SnowStartFall(void);

// A rider who is too high above the ground starts to fall.
static inline void SnowCheckFall(s32 section) {
    if (g_SnowCurSec == section && g_SnowRider.state.bytes[0] != SNOW_STATE_FALL &&
        (g_SnowRider.ground - g_SnowRider.position.vy) >> 12 > 0x240) {
        SnowStartFall();
    }
}

#endif
