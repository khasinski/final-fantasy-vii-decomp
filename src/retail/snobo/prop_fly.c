//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"

extern s16 g_SnowEventCount;
extern s16 g_SnowPropDefaultId;

void SnowPlaySfx(s32 channel, s32 sound, s32 volume);
void SnowPropFlyOut(SnowProp* prop);
void SnowPropFallen(SnowProp* prop);

void SnowPropHitCheck(SnowProp* prop) {
    if (prop->hitFlags) {
        g_SnowEventCount = prop->section;
        if (prop->hitFlags & 2) {
            prop->velX = prop->hitVx;
            prop->velY = -0x28000;
            prop->velZ = prop->hitVz;
            SnowPlaySfx(3, 0xF0, 0);
            prop->init.hitRadius = 0;
            prop->init.update = SnowPropFlyOut;
        } else {
            prop->init.update = SnowPropFallen;
        }
    }
}

void SnowPropFlyOut(SnowProp* prop) {
    if (prop->init.pos.y > prop->init.ground) {
        prop->active = 0;
        return;
    }

    prop->init.rot.pad = 0;
    prop->section = g_SnowPropDefaultId;
    prop->init.pos.x += prop->velX;
    prop->init.pos.y += prop->velY;
    prop->init.pos.z += prop->velZ;
    prop->velY += 4096;
    prop->init.rot.vx -= 32;
    if (prop->velY > 0) {
        prop->fade++;
    }
}

// Every kind of prop has its own copy of the routine that blinks and
// removes it after a hit.
void SnowPropFallen(SnowProp* prop) {
    if (prop->timer++ > 60 && prop->fade++ > 30) {
        prop->active = 0;
    }
}
