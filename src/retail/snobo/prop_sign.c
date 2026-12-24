//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"

void SnowPropSignHit(SnowProp* prop) {
    if (prop->timer) {
        if (prop->timer++ > SNOW_FADE_DELAY) {
            if (prop->fade++ > SNOW_FADE_FRAMES) {
                prop->active = 0;
            }
        }
    } else if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(2, SNOW_SFX_KNOCK_AWAY, 0);
        }
        prop->timer = 1;
    }
}
