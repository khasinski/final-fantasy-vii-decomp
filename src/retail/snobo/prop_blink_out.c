//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"

// Every kind of prop has its own copy of the routine that blinks and
// removes it after a hit.
void SnowPropFallen(SnowProp* prop) {
    if (prop->timer++ > 60 && prop->fade++ > 30) {
        prop->active = 0;
    }
}

void SnowPropSnowmanFade(SnowProp* prop) {
    if (prop->timer++ > 60 && prop->fade++ > 30) {
        prop->active = 0;
    }
}

void SnowPropHitState(SnowProp* prop) {
    if (prop->timer++ > 60 && prop->fade++ > 30) {
        prop->active = 0;
    }
}

void SnowPropIdle(SnowProp* prop) {
    if (prop->phase++ > 60 && prop->fade++ > 30) {
        prop->active = 0;
    }
}

void SnowPropHitAlt(SnowProp* prop) {
    if (prop->timer++ > 60 && prop->fade++ > 30) {
        prop->active = 0;
    }
}
