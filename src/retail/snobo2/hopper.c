//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"
#include "../snobo/tmd.h"

void SnowPropFallen(SnowProp* prop);
void SnowHopperWait(SnowProp* prop);
void SnowHopperJump(SnowProp* prop);
void SnowHopperHit(SnowProp* prop);
void SnowHopperThrown(SnowProp* prop);
void SnowPropBalloonCollect(SnowProp* prop);

SnowPropInit g_SnowHopperInit = SNOW_PROP(0, 0xE5, 0, SNOW_DRAW_G3, 0x40, 0x140, 0x100,
                                          SNOW_HITS(0, 0, SNOW_HIT_FALL, SNOW_STATE_CRASH), SnowHopperWait);
SnowPropInit g_SnowBalloonInit =
    SNOW_PROP(0xB8, 0, 0, SNOW_DRAW_FT3, 0x88, 0xC0, 0,
              SNOW_HITS(SNOW_HIT_PASS, SNOW_HIT_PASS, SNOW_HIT_PASS, SNOW_HIT_PASS), SnowPropBalloonCollect);

void SnowSpawnHopper(s16 section, SnowKindSpot* spot) {
    if (!g_SnowTimeTrial) {
        g_SnowHopperInit.model = spot->kind + 0xE6;
        SnowPlaceInit(&g_SnowHopperInit, section, (SnowSpot*)spot);
        g_SnowHopperInit.ground = g_SnowHopperInit.pos.y;
        SnowSpawnPropAs(section, &g_SnowHopperInit, SNOW_PROP_ACTIVE);
    }
}

void SnowHopperWait(SnowProp* prop) {
    if (prop->hitFlags) {
        if (prop->hitFlags & 2) {
            SnowHopperHit(prop);
            return;
        }
        prop->init.update = SnowPropFallen;
    }
    if (prop->timer++ >= 16) {
        prop->velY = -0x10000;
        prop->init.update = SnowHopperJump;
    }
}

void SnowHopperJump(SnowProp* prop) {
    s32 y;

    if (prop->hitFlags & 2) {
        SnowHopperHit(prop);
        return;
    }
    prop->velY += 0x1000;
    y = prop->velY;
    y += prop->init.pos.y;
    prop->init.pos.y = y;
    if (y > prop->init.ground) {
        prop->init.subModel = 0xE5;
        prop->timer = 0;
        prop->init.update = SnowHopperWait;
        prop->init.pos.y = prop->init.ground;
    } else {
        prop->init.subModel = 0xD0;
    }
}

void SnowHopperHit(SnowProp* prop) {
    prop->active = SNOW_PROP_KEPT;
    prop->timer = 0;
    prop->init.hitRadius = 0;
    prop->velX = prop->hitVx;
    prop->velY = -0x20000;
    prop->velZ = prop->hitVz;
    prop->init.update = SnowHopperThrown;
    SnowPlaySfx(3, 0x135, 0);
}

void SnowHopperThrown(SnowProp* prop) {
    if (prop->timer++ > 60) {
        if (prop->fade++ > 30) {
            prop->active = 0;
            return;
        }
    }
    prop->init.pos.x += prop->velX;
    prop->velY += 0x1000;
    prop->init.pos.y = prop->velY + prop->init.pos.y;
    prop->init.pos.z += prop->velZ;
    prop->init.rot.pad = 0;
    prop->init.rot.vx += 0x80;
}

// The balloons of the last kind stay for the time trial.
void SnowSpawnBalloon(s16 section, SnowKindSpot* spot) {
    if (spot->kind == 4 || !g_SnowTimeTrial) {
        g_SnowBalloonInit.param[0] = spot->kind;
        g_SnowBalloonInit.drawFlags = (((spot->kind + 0x1F0) << 6) & 0xFFFF) | 0x02000000;
        SnowPlaceInit(&g_SnowBalloonInit, section, (SnowSpot*)spot);
        g_SnowBalloonInit.pos.y -= 0xC0000;
        SnowSpawnPropAs(section, &g_SnowBalloonInit, SNOW_PROP_ACTIVE);
    }
}
