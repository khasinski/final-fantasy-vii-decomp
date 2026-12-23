//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"

#define SNOW_SWAYING_MOOGLE 0xEC

void SnowPropMoogleFade(SnowProp* prop);

#ifndef SNOW_SECOND_COURSE
void SnowPropMoogleIdle(SnowProp* prop) {
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(3, SNOW_SFX_PROP_HIT, 0);
            prop->init.update = SnowPropWobble;
        } else {
            prop->init.update = SnowPropMoogleFade;
        }
    }
    if (prop->init.model - 0xEA == 2) {
        SnowPropSway(prop);
    }
}
#endif

void SnowPropWobble(SnowProp* prop) {
    prop->init.rot.vx = -rsin(rsin(prop->timer << 5) >> 4) >> 3;
    prop->init.rot.pad = 0;
    if (prop->timer++ > 120) {
        if (prop->fade++ > 30) {
            prop->active = 0;
        }
    }
}

#ifndef SNOW_SECOND_COURSE
void SnowPropMoogleFade(SnowProp* prop) {
    if (prop->timer++ >= 0x3D) {
        if (prop->fade++ >= 0x1F) {
            prop->active = 0;
        }
    }
    if (prop->init.model - 0xEA == 2) {
        SnowPropSway(prop);
    }
}
#endif

void SnowPropSway(SnowProp* prop) {
    prop->init.rot.vz = rsin(rsin(prop->phase++ << 5) >> 4) >> 3;
    prop->init.rot.pad = 0;
}

#ifndef SNOW_SECOND_COURSE
void SnowPropSignHit(SnowProp* prop) {
    if (prop->timer) {
        if (prop->timer++ >= 0x3D) {
            if (prop->fade++ >= 0x1F) {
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
#endif
