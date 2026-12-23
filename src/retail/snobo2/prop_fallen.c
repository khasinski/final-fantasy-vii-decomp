//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"

void SnowPropFallen(SnowProp* prop) {
    if (prop->timer++ > 60) {
        if (prop->fade++ > 30) {
            prop->active = 0;
        }
    }
}
