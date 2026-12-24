//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"

void SnowPropRowFlagFall(SnowProp* prop);
void SnowPropRowFlagFade(SnowProp* prop);

void SnowPropRowFlag(SnowProp* prop) {
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            prop->init.update = SnowPropRowFlagFall;
            SnowPlaySfx(1, SNOW_SFX_KNOCK_AWAY, 0x7F);
        } else {
            prop->init.update = SnowPropRowFlagFade;
        }
    }
}

void SnowPropRowFlagFall(SnowProp* prop) {
    prop->init.rot.vx += rsin(prop->timer++ >> 1) >> 2;
    prop->init.rot.pad = 0;
    if (prop->init.rot.vx > 0x480) {
        prop->init.update = SnowPropRowFlagFade;
    }
}

void SnowPropRowFlagFade(SnowProp* prop) {
    if (prop->phase++ > SNOW_FADE_DELAY && prop->fade++ > SNOW_FADE_FRAMES) {
        prop->active = 0;
    }
}
