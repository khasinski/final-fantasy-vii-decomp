//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"
#include "../snobo/tmd.h"

void SnowHopperWait(SnowProp* prop);
void SnowHopperJump(SnowProp* prop);
void SnowHopperHit(SnowProp* prop);
void SnowHopperThrown(SnowProp* prop);
void SnowPropBalloonCollect(SnowProp* prop);

SnowPropInit g_SnowHopperInit = SNOW_PROP(0, SNOW_MODEL_LEGS_STAND, 0, SNOW_DRAW_G3, 0x40, 0x140, 0x100,
                                          SNOW_HITS(0, 0, SNOW_EFFECT_FALL, SNOW_STATE_CRASH), SnowHopperWait);
SnowPropInit g_SnowBalloonInit =
    SNOW_PROP(SNOW_MODEL_BALLOON, 0, 0, SNOW_DRAW_FT3, 0x88, 0xC0, 0,
              SNOW_HITS_TOUCH_ONLY, SnowPropBalloonCollect);

void SnowSpawnHopper(s16 section, SnowKindSpot* spot) {
    if (!g_SnowTimeTrial) {
        g_SnowHopperInit.model = spot->kind + SNOW_MODEL_HOPPER;
        SnowPlaceInit(&g_SnowHopperInit, section, &spot->spot);
        g_SnowHopperInit.pos.pad = g_SnowHopperInit.pos.vy;
        SnowSpawnPropAs(section, &g_SnowHopperInit, SNOW_PROP_ACTIVE);
    }
}

void SnowHopperWait(SnowProp* prop) {
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            SnowHopperHit(prop);
            return;
        }
        prop->init.update = SnowPropFallen;
    }
    if (prop->timer++ >= 16) {
        prop->velocity.vy = -0x10000;
        prop->init.update = SnowHopperJump;
    }
}

void SnowHopperJump(SnowProp* prop) {
    s32 y;

    if (prop->hitFlags & SNOW_HIT_FAST) {
        SnowHopperHit(prop);
        return;
    }
    prop->velocity.vy += SNOW_GRAVITY;
    y = prop->velocity.vy;
    y += prop->init.pos.vy;
    prop->init.pos.vy = y;
    if (y > SNOW_PROP_GROUND(prop)) {
        prop->init.subModel = SNOW_MODEL_LEGS_STAND;
        prop->timer = 0;
        prop->init.update = SnowHopperWait;
        prop->init.pos.vy = SNOW_PROP_GROUND(prop);
    } else {
        prop->init.subModel = SNOW_MODEL_LEGS_THROWN;
    }
}

void SnowHopperHit(SnowProp* prop) {
    prop->active = SNOW_PROP_KEPT;
    prop->timer = 0;
    prop->init.hitRadius = 0;
    prop->velocity.vx = prop->hitVx;
    prop->velocity.vy = -0x20000;
    prop->velocity.vz = prop->hitVz;
    prop->init.update = SnowHopperThrown;
    SnowPlaySfx(3, SNOW_SFX_BUMP, 0);
}

void SnowHopperThrown(SnowProp* prop) {
    if (prop->timer++ > SNOW_FADE_DELAY) {
        if (prop->fade++ > SNOW_FADE_FRAMES) {
            prop->active = 0;
            return;
        }
    }
    prop->init.pos.vx += prop->velocity.vx;
    prop->velocity.vy += SNOW_GRAVITY;
    prop->init.pos.vy = prop->velocity.vy + prop->init.pos.vy;
    prop->init.pos.vz += prop->velocity.vz;
    prop->init.rot.pad = 0;
    prop->init.rot.vx += 0x80;
}

// A time trial has only the balloons with the stars.
void SnowSpawnBalloon(s16 section, SnowKindSpot* spot) {
    if (spot->kind == SNOW_BALLOON_STARS || !g_SnowTimeTrial) {
        g_SnowBalloonInit.param[0] = spot->kind;
        g_SnowBalloonInit.drawFlags = (u16)getClut(0, spot->kind + SNOW_BALLOON_CLUT_Y) | SNOW_BALLOON_SEMI_TRANS;
        SnowPlaceInit(&g_SnowBalloonInit, section, &spot->spot);
        g_SnowBalloonInit.pos.vy -= SNOW_UNITS(192);
        SnowSpawnPropAs(section, &g_SnowBalloonInit, SNOW_PROP_ACTIVE);
    }
}
