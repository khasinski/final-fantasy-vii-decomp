//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include <game.h>
#include <akao.h>
#include "sections.h"
#include "../snobo/tmd.h"

#define SNOW_BANNER_FRAMES 60

extern SnowPropInit g_SnowBannerInit;

void SnowDrawTimeAttackBanner(s32 frame);
void SnowDrawSpeedUpBanner(s32 frame);
void SnowTimeAttackBanner(SnowProp* prop);
void SnowSpeedUpBanner(SnowProp* prop);
void SnowTreeFallPlusZ(SnowProp* prop);
void SnowTreeFallMinusZ(SnowProp* prop);
void SnowTreePlusZ(SnowProp* prop);
void SnowTreeMinusZ(SnowProp* prop);

SnowPropInit g_SnowTreePlusZInit = SNOW_PROP(0, 0, 0, SNOW_DRAW_FT3, 0x40, 0x200, 0x1C0,
                                            SNOW_HITS(0, 0, SNOW_STATE_CRASH_BACK, SNOW_STATE_CRASH), SnowTreePlusZ);
SnowPropInit g_SnowTreeMinusZInit = SNOW_PROP(0, 0, 0, SNOW_DRAW_FT3, 0x40, 0x200, 0x1C0,
                                             SNOW_HITS(0, 0, SNOW_STATE_CRASH_BACK, SNOW_STATE_CRASH), SnowTreeMinusZ);
SnowPropInit g_SnowModelInit = SNOW_PROP(0, 0, 0, SNOW_DRAW_FT3, 0, 0, 0, SNOW_HITS(0, 0, 0, 0), NULL);
SnowPropInit g_SnowPillarInit = SNOW_PROP(SNOW_MODEL_PILLAR, 0, 0, SNOW_DRAW_G3, 0x80, 0x170, 0x140,
                                          SNOW_HITS(0, 0, SNOW_STATE_CRASH_BACK, SNOW_STATE_CRASH), SnowPropObstacle);
SnowPropInit g_SnowRockInit = SNOW_PROP(0, 0, 0, SNOW_DRAW_G3, 0, 0x200, 0x1E0,
                                        SNOW_HITS(0, 0, SNOW_STATE_CRASH_BACK, SNOW_STATE_CRASH), SnowPropObstacle);

void SnowSpawnTimeAttackBanner(s16 section) {
    g_SnowBannerInit.update = SnowTimeAttackBanner;
    SnowSpawnPropAs(section, &g_SnowBannerInit, SNOW_PROP_KEPT);
}

void SnowTimeAttackBanner(SnowProp* prop) {
    SnowDrawTimeAttackBanner(prop->timer);
    if (prop->timer++ > SNOW_BANNER_FRAMES) {
        prop->active = 0;
    }
}

void SnowSpawnSpeedUpBanner(s16 section) {
    g_SnowBannerInit.update = SnowSpeedUpBanner;
    SnowSpawnPropAs(section, &g_SnowBannerInit, SNOW_PROP_KEPT);
}

void SnowSpeedUpBanner(SnowProp* prop) {
    SnowDrawSpeedUpBanner(prop->timer);
    if (prop->timer++ > SNOW_BANNER_FRAMES) {
        prop->active = 0;
    }
}

void SnowSpawnTreePlusZ(s16 section, SnowKindSpot* spot) {
    if (!g_SnowTimeTrial) {
        g_SnowTreePlusZInit.model = spot->kind + SNOW_MODEL_TREE;
        SnowPlaceInit(&g_SnowTreePlusZInit, section, &spot->spot);
        SnowSpawnPropAs(section, &g_SnowTreePlusZInit, SNOW_PROP_ACTIVE);
    }
}

void SnowTreePlusZ(SnowProp* prop) {
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            prop->init.update = SnowTreeFallPlusZ;
            SnowPlaySfx(1, SNOW_SFX_KNOCK_AWAY, AKAO_VOL_MAX);
        } else {
            prop->init.update = SnowPropFallen;
        }
    }
}

// Falls towards +Z. The two kinds of trees differ in this, not in the side of the course.
void SnowTreeFallPlusZ(SnowProp* prop) {
    prop->init.rot.vx -= rsin(prop->phase++ >> 1) >> 2;
    prop->init.rot.pad = 0;
    if (prop->init.rot.vx < -0x480) {
        prop->init.update = SnowPropFallen;
    }
}

void SnowSpawnTreeMinusZ(s16 section, SnowKindSpot* spot) {
    if (!g_SnowTimeTrial) {
        g_SnowTreeMinusZInit.model = spot->kind + SNOW_MODEL_TREE;
        SnowPlaceInit(&g_SnowTreeMinusZInit, section, &spot->spot);
        SnowSpawnPropAs(section, &g_SnowTreeMinusZInit, SNOW_PROP_ACTIVE);
    }
}

void SnowTreeMinusZ(SnowProp* prop) {
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            prop->init.update = SnowTreeFallMinusZ;
            SnowPlaySfx(1, SNOW_SFX_KNOCK_AWAY, AKAO_VOL_MAX);
        } else {
            prop->init.update = SnowPropFallen;
        }
    }
}

// Falls towards -Z.
void SnowTreeFallMinusZ(SnowProp* prop) {
    prop->init.rot.vx += rsin(prop->phase++ >> 1) >> 2;
    prop->init.rot.pad = 0;
    if (prop->init.rot.vx > 0x480) {
        prop->init.update = SnowPropFallen;
    }
}

void SnowSpawnModel(s16 section, SnowModelSpot* spot) {
    g_SnowModelInit.model = spot->model;
    g_SnowModelInit.subModel = spot->subModel;
    SnowPlaceInit(&g_SnowModelInit, section, &spot->spot);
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
            g_SnowRockInit.model = SNOW_MODEL_ROCK_LARGE;
            g_SnowRockInit.hitRadius = 0x100;
        } else {
            g_SnowRockInit.model = SNOW_MODEL_ROCK;
            g_SnowRockInit.hitRadius = 0xC0;
        }
        SnowPlaceInit(&g_SnowRockInit, section, &spot->spot);
        SnowSpawnPropAs(section, &g_SnowRockInit, SNOW_PROP_ACTIVE);
    }
}
