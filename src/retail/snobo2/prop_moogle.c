//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"
#include "../snobo/tmd.h"

void SnowMoogleIdle(SnowProp* prop);

SnowPropInit g_SnowMoogleInit = SNOW_PROP(0, 0, 1, SNOW_DRAW_G3, 0x98, 0x200, 0x1C0,
                                          SNOW_HITS(0, 0, SNOW_STATE_CRASH_BACK, SNOW_STATE_CRASH), SnowMoogleIdle);

void SnowSpawnMoogle(s16 section, SnowKindSpot* spot) {
    if (!g_SnowTimeTrial) {
        g_SnowMoogleInit.param[0] = spot->kind;
        g_SnowMoogleInit.model = spot->kind + 0xB2;
        SnowPlaceInit(&g_SnowMoogleInit, section, (SnowSpot*)spot);
        SnowSpawnPropAs(section, &g_SnowMoogleInit, SNOW_PROP_ACTIVE);
    }
}

void SnowMoogleIdle(SnowProp* prop) {
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(3, SNOW_SFX_PROP_HIT, 0);
            prop->init.update = SnowPropWobble;
        } else {
            prop->init.update = SnowPropFallen;
        }
    }
    if (prop->init.param[0] == 2) {
        SnowPropSway(prop);
    }
}

#include "../snobo/prop_moogle.c"
