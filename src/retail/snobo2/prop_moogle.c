//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"

extern SnowPropInit g_SnowMoogleInit;

void SnowPropFallen(SnowProp* prop);
void SnowPropWobble(SnowProp* prop);
void SnowPropSway(SnowProp* prop);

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
        if (prop->hitFlags & 2) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(3, 0xF0, 0);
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
