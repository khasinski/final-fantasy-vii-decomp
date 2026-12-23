//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"

void SnowPlaySfx(s32 channel, s32 sound, s32 volume);
void SnowPropHitState(SnowProp* prop);

void SnowPropHitSfx(SnowProp* prop) {
    if (prop->hitFlags != 0) {
        if (prop->hitFlags & 2) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(2, 0x10C, 0);
        }
        prop->init.update = SnowPropHitState;
    }
}

// Every kind of prop has its own copy of the routine that blinks and
// removes it after a hit.
void SnowPropHitState(SnowProp* prop) {
    if (prop->timer++ > 60 && prop->fade++ > 30) {
        prop->active = 0;
    }
}
