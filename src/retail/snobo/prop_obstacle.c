//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"

#ifdef SNOW_SECOND_COURSE
#define SNOW_OBSTACLE_AFTER_HIT SnowPropFallen
#else
#define SNOW_OBSTACLE_AFTER_HIT SnowPropObstacleFade
#endif

void SNOW_OBSTACLE_AFTER_HIT(SnowProp* prop);

// Pillars and rocks.
void SnowPropObstacle(SnowProp* prop) {
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(2, SNOW_SFX_KNOCK_AWAY, 0);
        }
        prop->init.update = SNOW_OBSTACLE_AFTER_HIT;
    }
}

#ifndef SNOW_SECOND_COURSE
void SnowPropObstacleFade(SnowProp* prop) {
    SnowFadeAfterHit(prop);
}
#endif
