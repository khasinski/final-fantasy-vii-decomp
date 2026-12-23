//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"

void SnowPropBounce(SnowProp* prop) {
    if (prop->timer++ > 40) {
        if (prop->fade++ > 30) {
            prop->active = 0;
            return;
        }
    }
    prop->init.pos.x += prop->velX;
    prop->init.pos.y += prop->velY;
    prop->init.pos.z += prop->velZ;
    prop->velY += 4096;
}

// Every kind of prop has its own copy of the routine that blinks and
// removes it after a hit.
void SnowPropSnowmanFade(SnowProp* prop) {
    if (prop->timer++ > 60 && prop->fade++ > 30) {
        prop->active = 0;
    }
}
