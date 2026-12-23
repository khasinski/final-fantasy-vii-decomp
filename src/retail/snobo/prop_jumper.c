//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "snow.h"
#include "props.h"

s32 rand(void);
void SnowPropFlyOut(SnowProp* prop);
void SnowPropFallen(SnowProp* prop);

void SnowPropHitCheck(SnowProp* prop) {
    if (prop->hitFlags) {
        g_SnowHitSection = prop->section;
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->velX = prop->hitVx;
            prop->velY = -0x28000;
            prop->velZ = prop->hitVz;
            SnowPlaySfx(3, SNOW_SFX_PROP_HIT, 0);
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
    prop->section = g_SnowCurSec;
    prop->init.pos.x += prop->velX;
    prop->init.pos.y += prop->velY;
    prop->init.pos.z += prop->velZ;
    prop->velY += SNOW_GRAVITY;
    prop->init.rot.vx -= 32;
    if (prop->velY > 0) {
        prop->fade++;
    }
}

#ifndef SNOW_SECOND_COURSE
// Every kind of prop has its own copy of the routine that blinks and
// removes it after a hit.
void SnowPropFallen(SnowProp* prop) {
    if (prop->timer++ > SNOW_FADE_DELAY && prop->fade++ > SNOW_FADE_FRAMES) {
        prop->active = 0;
    }
}

void SnowPropJumpBob(SnowProp* prop) {
    if (prop->hitFlags) {
        g_SnowHitSection = prop->section;
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->velY = -0x28000;
            prop->velX = prop->hitVx;
            prop->velZ = prop->hitVz;
            SnowPlaySfx(3, SNOW_SFX_PROP_HIT, 0);
            prop->init.hitRadius = 0;
            prop->init.update = SnowPropFlyOut;
        } else {
            prop->init.update = SnowPropFallen;
        }
    } else {
        if (prop->timer-- < 0) {
            prop->velY = -0x8000;
            prop->timer = (rand() & 0x1F) + 0x20;
        }
        prop->init.pos.y += prop->velY;
        prop->velY += SNOW_GRAVITY;
        if (prop->init.pos.y > prop->init.ground) {
            prop->init.pos.y = prop->init.ground;
            prop->velY = 0;
        }
    }
}
#endif
