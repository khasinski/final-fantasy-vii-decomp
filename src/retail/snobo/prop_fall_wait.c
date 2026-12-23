//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"
#include "sections.h"

s32 rand(void);
void SnowPropDropBounce(SnowProp* prop);
void SnowPropBallBounce(SnowProp* prop);

// The icicle drops when the rider comes close.
void SnowPropIcicleWait(SnowProp* prop) {
    s32 dx;
    s32 dz;

    prop->fade = -(prop->section - g_SnowCurSec >= 3);
    dx = (g_SnowRider.position.vx - prop->init.pos.x) >> 12;
    dz = (g_SnowRider.position.vz - prop->init.pos.z) >> 12;
    if (SquareRoot0(dx * dx + dz * dz) < g_SnowRider.speed + 0x400) {
        prop->init.update = SnowPropDropBounce;
        if (prop->init.param[0] & 1) {
            prop->init.hitRadius = 0x60;
        } else {
            prop->init.hitRadius = 0x40;
        }
        prop->init.hitAbove = 0x100;
        prop->init.hitBelow = 0x100;
    }
}

void SnowPropBallWait(SnowProp* prop) {
    if (prop->section - g_SnowCurSec < 4) {
        if (--prop->timer != -1) {
            prop->fade = -1;
            return;
        }
        prop->init.hitRadius = 0xA0;
        prop->fade = 0;
        prop->velY = 0x8000;
        prop->bounces = 0;
        prop->timer = prop->init.param[3];
        prop->init.pos.x = prop->init.param[0];
        prop->init.pos.y = ((rand() & 0xF) << 16) + prop->init.param[1];
        prop->init.pos.z = prop->init.param[2];
        prop->init.update = SnowPropBallBounce;
    }
}
