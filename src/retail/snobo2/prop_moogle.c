//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"
#include "../snobo/tmd.h"

void SnowPropMoogleIdle(SnowProp* prop);

SnowPropInit g_SnowMoogleInit = SNOW_PROP(0, 0, 1, SNOW_DRAW_G3, 0x98, 0x200, 0x1C0,
                                          SNOW_HITS(0, 0, SNOW_STATE_CRASH_BACK, SNOW_STATE_CRASH), SnowPropMoogleIdle);

void SnowSpawnMoogle(s16 section, SnowKindSpot* spot) {
    if (!g_SnowTimeTrial) {
        g_SnowMoogleInit.param[0] = spot->kind;
        g_SnowMoogleInit.model = spot->kind + 0xB2;
        SnowPlaceInit(&g_SnowMoogleInit, section, (SnowSpot*)spot);
        SnowSpawnPropAs(section, &g_SnowMoogleInit, SNOW_PROP_ACTIVE);
    }
}

#include "../snobo/prop_moogle.c"
