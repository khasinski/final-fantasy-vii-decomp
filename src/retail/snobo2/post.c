//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"
#include "../snobo/tmd.h"

void SnowPropFallen(SnowProp* prop);
void SnowPropFadeOut(SnowProp* prop);
void SnowPostFallLeft(SnowProp* prop);
void SnowPostFallRight(SnowProp* prop);
void SnowIcicleWait(SnowProp* prop);
void SnowIcicleDrop(SnowProp* prop);
void SnowPost(SnowProp* prop);

SnowPropInit g_SnowPostInit = SNOW_PROP(0xF4, 0, 0, SNOW_DRAW_G3, 0x40, 0xC0, 0xA0,
                                        SNOW_HITS(0, 0, SNOW_HIT_FALL, SNOW_STATE_CRASH), SnowPost);
SnowPropInit g_SnowIcicleInit = SNOW_PROP(0, 0, 0, SNOW_DRAW_G3_SEMI_TRANS, 0, 0, 0,
                                          SNOW_HITS(0, 0, SNOW_STATE_CRASH_BACK, SNOW_STATE_CRASH_BACK), NULL);

void SnowSpawnPost(s16 section, SnowSpot* spot) {
    if (!g_SnowTimeTrial) {
        SnowPlaceInit(&g_SnowPostInit, section, spot);
        SnowSpawnPropAs(section, &g_SnowPostInit, SNOW_PROP_ACTIVE);
    }
}

void SnowPost(SnowProp* prop) {
    if (prop->hitFlags) {
        if (prop->hitFlags & 2) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(2, 0x10C, 0);
            prop->init.update = g_SnowTrackYaw & 0x800 ? SnowPostFallLeft : SnowPostFallRight;
        } else {
            prop->init.update = SnowPropFallen;
        }
    }
}

void SnowPostFallLeft(SnowProp* prop) {
    prop->timer += 8;
    prop->init.rot.vx = prop->init.rot.vx - prop->timer;
    prop->init.rot.pad = 0;
    if (prop->init.rot.vx < -0x500) {
        prop->timer = 0;
        prop->init.update = SnowPropFallen;
    }
}

void SnowPostFallRight(SnowProp* prop) {
    prop->timer += 8;
    prop->init.rot.vx = prop->timer + prop->init.rot.vx;
    prop->init.rot.pad = 0;
    if (prop->init.rot.vx > 0x500) {
        prop->timer = 0;
        prop->init.update = SnowPropFallen;
    }
}

void SnowSpawnIcicle(s16 section, SnowIcicleSpot* spot) {
    if (!g_SnowTimeTrial) {
        g_SnowIcicleInit.update = spot->fixed ? NULL : SnowIcicleWait;
        SnowPlaceInit(&g_SnowIcicleInit, section, (SnowSpot*)spot);
        g_SnowIcicleInit.param[0] = spot->large;
        g_SnowIcicleInit.model = spot->large ? 0xF1 : 0xF6;
        g_SnowIcicleInit.ground = g_SnowIcicleInit.pos.y;
        g_SnowIcicleInit.pos.y -= spot->height << 12;
        SnowSpawnPropAs(section, &g_SnowIcicleInit, SNOW_PROP_ACTIVE);
    }
}

// The icicle drops when the rider comes close.
void SnowIcicleWait(SnowProp* prop) {
    s32 dx;
    s32 dz;

    prop->fade = -(prop->section - g_SnowCurSec >= 3);
    dx = (g_SnowRider.position.vx - prop->init.pos.x) >> 12;
    dz = (g_SnowRider.position.vz - prop->init.pos.z) >> 12;
    if (SquareRoot0(dx * dx + dz * dz) < g_SnowRider.speed + 0x400) {
        prop->init.update = SnowIcicleDrop;
        if (prop->init.param[0]) {
            prop->init.hitRadius = 0x180;
        } else {
            prop->init.hitRadius = 0x40;
        }
        prop->init.hitAbove = 0x100;
        prop->init.hitBelow = 0x100;
    }
}

void SnowIcicleDrop(SnowProp* prop) {
    prop->velY += 0x1000;
    prop->init.pos.y += prop->velY;
    if (prop->init.pos.y > prop->init.ground) {
        prop->init.update = SnowPropFadeOut;
        prop->timer = 60;
    }
    if (!prop->phase && prop->init.pos.y > prop->init.ground - 0x20000) {
        SnowPlaySfx(3, 0x1AB, 0);
        prop->phase = 1;
    }
    if (prop->hitFlags & 2) {
        SnowPlaySfx(2, 0xF0, 0);
        prop->hitFlags = 0;
        prop->init.hitRadius = 0;
    }
}
