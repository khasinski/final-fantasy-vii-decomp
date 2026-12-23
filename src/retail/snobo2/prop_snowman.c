//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"
#include "../snobo/tmd.h"

void SnowSpawnAmbusher(SnowProp* prop);
void SnowSpawnThrownRacer(SnowProp* prop);
void SnowSpawnHiddenRacer(SnowProp* prop, s32 right);

void SnowPropSnowman(SnowProp* prop);

SnowPropInit g_SnowSnowmanInit = SNOW_PROP(0xBC, 0, 0, SNOW_DRAW_G3, 0x100, 0x80, 0x60,
                                           SNOW_HITS(0, 0, SNOW_HIT_STOP, SNOW_STATE_CRASH), SnowPropSnowman);

void SnowSpawnSnowman(s16 section, SnowKindSpot* spot) {
    g_SnowSnowmanInit.param[0] = spot->kind;
    if (!g_SnowTimeTrial) {
        SnowPlaceInit(&g_SnowSnowmanInit, section, (SnowSpot*)spot);
        SnowSpawnPropAs(section, &g_SnowSnowmanInit, SNOW_PROP_ACTIVE);
    }
}

#include "../snobo/prop_snowman.c"
