//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"

// The moogle of kind 2 sways. The first course knows the kind only by the model.
// On the first course every kind of prop has its own copy of the routine that blinks and removes it after a hit. On the
// second one all of them use SnowPropFallen.
#ifdef SNOW_SECOND_COURSE
#define SNOW_MOOGLE_KIND(prop) ((prop)->init.param[0])
#define SNOW_MOOGLE_AFTER_HIT SnowPropFallen
#else
#define SNOW_MOOGLE_KIND(prop) ((prop)->init.model - SNOW_MODEL_MOOGLE)
#define SNOW_MOOGLE_AFTER_HIT SnowPropMoogleFade
#endif

void SNOW_MOOGLE_AFTER_HIT(SnowProp* prop);

void SnowPropMoogleIdle(SnowProp* prop) {
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(3, SNOW_SFX_PROP_HIT, 0);
            prop->init.update = SnowPropWobble;
        } else {
            prop->init.update = SNOW_MOOGLE_AFTER_HIT;
        }
    }
    if (SNOW_MOOGLE_KIND(prop) == 2) {
        SnowPropSway(prop);
    }
}

void SnowPropWobble(SnowProp* prop) {
    prop->init.rot.vx = -rsin(rsin(prop->timer << 5) >> 4) >> 3;
    prop->init.rot.pad = 0;
    if (prop->timer++ > 120) {
        if (prop->fade++ > SNOW_FADE_FRAMES) {
            prop->active = 0;
        }
    }
}

#ifndef SNOW_SECOND_COURSE
void SnowPropMoogleFade(SnowProp* prop) {
    if (prop->timer++ > SNOW_FADE_DELAY) {
        if (prop->fade++ > SNOW_FADE_FRAMES) {
            prop->active = 0;
        }
    }
    if (SNOW_MOOGLE_KIND(prop) == 2) {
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
#endif
