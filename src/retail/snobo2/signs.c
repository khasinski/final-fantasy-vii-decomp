//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"
#include "../snobo/tmd.h"

extern SnowPropInit g_SnowSparkleInit;

void SnowDrawBonusRing(s32 frame);
void SnowDrawBonusStars(s32 frame);
void SnowBonusRing(SnowProp* prop);
void SnowBonusStars(SnowProp* prop);
void SnowLeftSignFall(SnowProp* prop);
void SnowRightSignFall(SnowProp* prop);
void SnowLeftSign(SnowProp* prop);
void SnowRightSign(SnowProp* prop);
void SnowPropObstacle(SnowProp* prop);

SnowPropInit g_SnowLeftSignInit = SNOW_PROP(0, 0, 0, SNOW_DRAW_FT3, 0x40, 0x200, 0x1C0,
                                            SNOW_HITS(0, 0, SNOW_STATE_CRASH_BACK, SNOW_STATE_CRASH), SnowLeftSign);
SnowPropInit g_SnowRightSignInit = SNOW_PROP(0, 0, 0, SNOW_DRAW_FT3, 0x40, 0x200, 0x1C0,
                                             SNOW_HITS(0, 0, SNOW_STATE_CRASH_BACK, SNOW_STATE_CRASH), SnowRightSign);
SnowPropInit g_SnowModelInit = SNOW_PROP(0, 0, 0, SNOW_DRAW_FT3, 0, 0, 0, SNOW_HITS(0, 0, 0, 0), NULL);
SnowPropInit g_SnowPillarInit = SNOW_PROP(0xF0, 0, 0, SNOW_DRAW_G3, 0x80, 0x170, 0x140,
                                          SNOW_HITS(0, 0, SNOW_STATE_CRASH_BACK, SNOW_STATE_CRASH), SnowPropObstacle);
SnowPropInit g_SnowRockInit = SNOW_PROP(0, 0, 0, SNOW_DRAW_G3, 0, 0x200, 0x1E0,
                                        SNOW_HITS(0, 0, SNOW_STATE_CRASH_BACK, SNOW_STATE_CRASH), SnowPropObstacle);

void SnowSpawnBonusRing(s16 section) {
    g_SnowSparkleInit.update = SnowBonusRing;
    SnowSpawnPropAs(section, &g_SnowSparkleInit, SNOW_PROP_KEPT);
}

void SnowBonusRing(SnowProp* prop) {
    SnowDrawBonusRing(prop->timer);
    if (prop->timer++ > 60) {
        prop->active = 0;
    }
}

void SnowSpawnBonusStars(s16 section) {
    g_SnowSparkleInit.update = SnowBonusStars;
    SnowSpawnPropAs(section, &g_SnowSparkleInit, SNOW_PROP_KEPT);
}

void SnowBonusStars(SnowProp* prop) {
    SnowDrawBonusStars(prop->timer);
    if (prop->timer++ > 60) {
        prop->active = 0;
    }
}

void SnowSpawnLeftSign(s16 section, SnowKindSpot* spot) {
    if (!g_SnowTimeTrial) {
        g_SnowLeftSignInit.model = spot->kind + 0xAE;
        SnowPlaceInit(&g_SnowLeftSignInit, section, (SnowSpot*)spot);
        SnowSpawnPropAs(section, &g_SnowLeftSignInit, SNOW_PROP_ACTIVE);
    }
}

void SnowLeftSign(SnowProp* prop) {
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            prop->init.update = SnowLeftSignFall;
            SnowPlaySfx(1, SNOW_SFX_KNOCK_AWAY, 127);
        } else {
            prop->init.update = SnowPropFallen;
        }
    }
}

void SnowLeftSignFall(SnowProp* prop) {
    prop->init.rot.vx -= rsin(prop->phase++ >> 1) >> 2;
    prop->init.rot.pad = 0;
    if (prop->init.rot.vx < -0x480) {
        prop->init.update = SnowPropFallen;
    }
}

void SnowSpawnRightSign(s16 section, SnowKindSpot* spot) {
    if (!g_SnowTimeTrial) {
        g_SnowRightSignInit.model = spot->kind + 0xAE;
        SnowPlaceInit(&g_SnowRightSignInit, section, (SnowSpot*)spot);
        SnowSpawnPropAs(section, &g_SnowRightSignInit, SNOW_PROP_ACTIVE);
    }
}

void SnowRightSign(SnowProp* prop) {
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            prop->init.update = SnowRightSignFall;
            SnowPlaySfx(1, SNOW_SFX_KNOCK_AWAY, 127);
        } else {
            prop->init.update = SnowPropFallen;
        }
    }
}

void SnowRightSignFall(SnowProp* prop) {
    prop->init.rot.vx += rsin(prop->phase++ >> 1) >> 2;
    prop->init.rot.pad = 0;
    if (prop->init.rot.vx > 0x480) {
        prop->init.update = SnowPropFallen;
    }
}

void SnowSpawnModel(s16 section, SnowModelSpot* spot) {
    g_SnowModelInit.model = spot->model;
    g_SnowModelInit.subModel = spot->subModel;
    SnowPlaceInit(&g_SnowModelInit, section, (SnowSpot*)spot);
    SnowSpawnPropAs(section, &g_SnowModelInit, SNOW_PROP_ACTIVE);
}

void SnowSpawnPillar(s16 section, SnowSpot* spot) {
    if (!g_SnowTimeTrial) {
        SnowPlaceInit(&g_SnowPillarInit, section, spot);
        SnowSpawnPropAs(section, &g_SnowPillarInit, SNOW_PROP_ACTIVE);
    }
}

void SnowSpawnRock(s16 section, SnowKindSpot* spot) {
    if (!g_SnowTimeTrial) {
        if (spot->kind) {
            g_SnowRockInit.model = 0xF2;
            g_SnowRockInit.hitRadius = 0x100;
        } else {
            g_SnowRockInit.model = 0xF3;
            g_SnowRockInit.hitRadius = 0xC0;
        }
        SnowPlaceInit(&g_SnowRockInit, section, (SnowSpot*)spot);
        SnowSpawnPropAs(section, &g_SnowRockInit, SNOW_PROP_ACTIVE);
    }
}
