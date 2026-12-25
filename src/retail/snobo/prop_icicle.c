//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"
#include "tmd.h"

// The first game keeps the kind of the icicle, the second one only whether it is large.
#ifdef SNOW_SECOND_COURSE
#define SNOW_ICICLE_IS_LARGE(prop) ((prop)->init.param[0])
#define SNOW_LARGE_ICICLE_RADIUS 0x180
#else
#include "sections.h"
#define SNOW_ICICLE_IS_LARGE(prop) ((prop)->init.param[0] & SNOW_ICICLE_LARGE)
#define SNOW_LARGE_ICICLE_RADIUS 0x60
#endif

void SnowPropIcicleDrop(SnowProp* prop);

// The icicle drops when the rider comes close.
void SnowPropIcicleWait(SnowProp* prop) {
    s32 dx;
    s32 dz;

    prop->fade = -(prop->section - g_SnowCurSec >= 3);
    dx = (g_SnowRider.position.vx - prop->init.pos.vx) >> 12;
    dz = (g_SnowRider.position.vz - prop->init.pos.vz) >> 12;
    if (SquareRoot0(dx * dx + dz * dz) < g_SnowRider.speed + 0x400) {
        prop->init.update = SnowPropIcicleDrop;
        if (SNOW_ICICLE_IS_LARGE(prop)) {
            prop->init.hitRadius = SNOW_LARGE_ICICLE_RADIUS;
        } else {
            prop->init.hitRadius = 0x40;
        }
        prop->init.hitAbove = 0x100;
        prop->init.highFrom = 0x100;
    }
}

void SnowPropIcicleDrop(SnowProp* prop) {
#ifndef SNOW_SECOND_COURSE
    if (prop->timer++ < 8) {
        prop->init.drawMode = SNOW_DRAW_G3_GLOW;
        prop->init.drawFlags = (8 - prop->timer) << 7;
    } else {
        prop->init.drawMode = SNOW_DRAW_G3;
    }
#endif

    prop->velocity.vy += SNOW_GRAVITY;
    prop->init.pos.vy += prop->velocity.vy;
    if (prop->init.pos.vy > SNOW_PROP_GROUND(prop)) {
        prop->init.update = SnowPropFadeOut;
        prop->timer = SNOW_FADE_DELAY;
    }
    if (!prop->phase && prop->init.pos.vy > SNOW_PROP_GROUND(prop) - SNOW_UNITS(32)) {
        SnowPlaySfx(3, SNOW_SFX_THUD, 0);
        prop->phase = 1;
    }
    if (prop->hitFlags & SNOW_HIT_FAST) {
        SnowPlaySfx(2, SNOW_SFX_PROP_HIT, 0);
        prop->hitFlags = 0;
        prop->init.hitRadius = 0;
    }
}
