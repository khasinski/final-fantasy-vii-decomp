//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"
#include "../snobo/tmd.h"

void SnowPostFallLeft(SnowProp* prop);
void SnowPostFallRight(SnowProp* prop);
void SnowPost(SnowProp* prop);

SnowPropInit g_SnowPostInit = SNOW_PROP(SNOW_MODEL_POST, 0, 0, SNOW_DRAW_G3, 0x40, 0xC0, 0xA0,
                                        SNOW_HITS(0, 0, SNOW_EFFECT_FALL, SNOW_STATE_CRASH), SnowPost);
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
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(2, SNOW_SFX_KNOCK_AWAY, 0);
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
        g_SnowIcicleInit.update = spot->fixed ? NULL : SnowPropIcicleWait;
        SnowPlaceInit(&g_SnowIcicleInit, section, &spot->spot);
        g_SnowIcicleInit.param[0] = spot->large;
        g_SnowIcicleInit.model = spot->large ? SNOW_MODEL_ICICLE_LARGE : SNOW_MODEL_ICICLE;
        g_SnowIcicleInit.pos.pad = g_SnowIcicleInit.pos.vy;
        g_SnowIcicleInit.pos.vy -= spot->height << 12;
        SnowSpawnPropAs(section, &g_SnowIcicleInit, SNOW_PROP_ACTIVE);
    }
}

#include "../snobo/prop_icicle.c"
