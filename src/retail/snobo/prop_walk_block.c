//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"

void SnowPropHitBounce(SnowProp* prop);
void SnowPropHitAlt(SnowProp* prop);

void SnowPropWalkBlock(SnowProp* prop) {
    if (prop->hitFlags) {
        if (prop->hitFlags & 2) {
            prop->init.hitRadius = 0;
            prop->init.update = SnowPropHitBounce;
        } else {
            prop->init.update = SnowPropHitAlt;
        }
    }
}
