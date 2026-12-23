//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"

void SnowPlaySfx(s32 channel, s32 sound, s32 volume);

void SnowPropFadeOut(SnowProp* prop) {
    if (prop->timer) {
        prop->timer--;
        if (prop->hitFlags & 2) {
            SnowPlaySfx(2, 0xF0, 0);
            prop->hitFlags = 0;
            prop->init.hitRadius = 0;
        }
    } else {
        prop->init.hitRadius = 0;
        if (prop->fade++ > 30) {
            prop->active = 0;
        }
    }
}
