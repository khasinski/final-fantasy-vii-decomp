//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"

extern s16 g_SnowTriggerId;
extern s16 g_SnowCurSec;

void SnowPlaySfx(s32 channel, s32 sound, s32 volume);

void SnowPropHitSpinFly(SnowProp* prop) {
    if (prop->hitFlags & 2) {
        prop->hitFlags = 0;
        prop->velY = -0x20000;
        prop->velX = prop->hitVx;
        prop->velZ = prop->hitVz;
        SnowPlaySfx(3, 0x135, 0);
        prop->init.model = 0x105;
        prop->init.subModel = 0x10B;
        g_SnowTriggerId = prop->section;
    }
    prop->init.pos.y += prop->velY;
    if (prop->init.pos.y > prop->init.ground) {
        prop->active = 0;
    } else {
        prop->velY += 0x1000;
        prop->init.pos.x += prop->velX;
        prop->init.pos.z += prop->velZ;
        prop->init.rot.pad = 0;
        prop->init.rot.vy += 0x100;
        prop->section = g_SnowCurSec;
    }
}

// Every kind of prop has its own copy of the routine that blinks and
// removes it after a hit.
void SnowPropHitAlt(SnowProp* prop) {
    if (prop->timer++ > 60 && prop->fade++ > 30) {
        prop->active = 0;
    }
}
