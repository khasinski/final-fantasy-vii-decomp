//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"
#include "snow.h"

void SnowPropWalkPatrol(SnowProp* prop);
void SnowPropWalkBlock(SnowProp* prop);

// Starts once the rider has passed the turning point.
void SnowPropWalkWait(SnowProp* prop) {
    if (g_SnowRider.position.vz < prop->init.param[1]) {
        if (g_SnowRider.speed > 0x200) {
            prop->init.update = SnowPropWalkPatrol;
        } else {
            prop->init.update = SnowPropWalkBlock;
        }
    }
}
