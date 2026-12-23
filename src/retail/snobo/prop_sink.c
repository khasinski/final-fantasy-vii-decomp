//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"

void SnowPropIdle(SnowProp* prop);

void SnowPropSink(SnowProp* prop) {
    prop->init.rot.vx += rsin(prop->timer++ >> 1) >> 2;
    prop->init.rot.pad = 0;
    if (prop->init.rot.vx > 0x480) {
        prop->init.update = SnowPropIdle;
    }
}

// Every kind of prop has its own copy of the routine that blinks and
// removes it after a hit.
void SnowPropIdle(SnowProp* prop) {
    if (prop->phase++ > 60 && prop->fade++ > 30) {
        prop->active = 0;
    }
}
