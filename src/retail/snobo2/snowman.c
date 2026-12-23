//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"
#include "../snobo/tmd.h"

void SnowPropFallen(SnowProp* prop);
void SnowPropBounce(SnowProp* prop);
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

// A snowman breaks into three pieces and may have something inside.
void SnowPropSnowman(SnowProp* prop) {
    SnowProp* piece;

    if (prop->hitFlags) {
        if (prop->hitFlags & 2) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(3, 0xF0, 0);
            prop->velX = -0x1260;
            prop->velZ = -0x1A40;
            prop->velY = -0x24000;
            prop->init.hitRadius = 0;
            prop->init.update = SnowPropBounce;
            prop->init.model++;
            piece = SnowAllocProp();
            if (piece) {
                *piece = *prop;
                piece->velX = -prop->velZ;
                prop->velY = -0x24800;
                piece->velZ = prop->velX;
                piece->init.model = prop->init.model + 1;
                piece = SnowAllocProp();
                if (piece) {
                    *piece = *prop;
                    piece->velX = prop->velZ;
                    prop->velY = -0x23800;
                    piece->velZ = -prop->velX;
                    piece->init.model = prop->init.model + 2;
                    switch (prop->init.param[0]) {
                    case 1:
                        SnowSpawnAmbusher(prop);
                        break;
                    case 2:
                        SnowSpawnThrownRacer(prop);
                        break;
                    case 3:
                        SnowSpawnHiddenRacer(prop, 0);
                        break;
                    case 4:
                        SnowSpawnHiddenRacer(prop, 1);
                        break;
                    }
                }
            }
        } else {
            prop->init.update = SnowPropFallen;
        }
    }
}
