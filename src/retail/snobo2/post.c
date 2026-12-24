//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"
#include "../snobo/tmd.h"

void SnowPostFallPlusZ(SnowProp* prop);
void SnowPostFallMinusZ(SnowProp* prop);
void SnowPost(SnowProp* prop);

SnowPropInit g_SnowPostInit = SNOW_PROP(SNOW_MODEL_POST, 0, 0, SNOW_DRAW_G3, 0x40, 0xC0, 0xA0,
                                        SNOW_HITS(0, 0, SNOW_EFFECT_FALL, SNOW_STATE_CRASH), SnowPost);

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
            prop->init.update = g_SnowTrackYaw & 0x800 ? SnowPostFallPlusZ : SnowPostFallMinusZ;
        } else {
            prop->init.update = SnowPropFallen;
        }
    }
}

// Falls the way the rider goes: in the direction of +Z on these courses, and below in that of -Z.
void SnowPostFallPlusZ(SnowProp* prop) {
    prop->timer += 8;
    prop->init.rot.vx = prop->init.rot.vx - prop->timer;
    prop->init.rot.pad = 0;
    if (prop->init.rot.vx < -0x500) {
        prop->timer = 0;
        prop->init.update = SnowPropFallen;
    }
}

void SnowPostFallMinusZ(SnowProp* prop) {
    prop->timer += 8;
    prop->init.rot.vx = prop->timer + prop->init.rot.vx;
    prop->init.rot.pad = 0;
    if (prop->init.rot.vx > 0x500) {
        prop->timer = 0;
        prop->init.update = SnowPropFallen;
    }
}
