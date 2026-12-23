//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "snow.h"
#include "props.h"

// On the first course every kind of prop has its own copy of the routine that blinks and removes it after a hit. On the
// second one all of them use SnowPropFallen.
#ifdef SNOW_SECOND_COURSE
#define SNOW_BALLOON_MODEL 0xB8
#define SNOW_BALLOON_TIME 60
#define SNOW_PROP_AFTER_HIT SnowPropFallen
#else
#define SNOW_BALLOON_MODEL 0xF0
#define SNOW_BALLOON_TIME 120
#define SNOW_PROP_AFTER_HIT SnowPropObstacleFade
#endif

u16 g_SnowBalloonPoints[6] = {1, 3, 5};

#ifdef SNOW_SECOND_COURSE
// Both take a section, which the original leaves out here. They stay in any section.
void SnowSpawnBonusRing();
void SnowSpawnBonusStars();
#endif
void SNOW_PROP_AFTER_HIT(SnowProp* prop);
void SnowPropFloat(SnowProp* prop);
void SnowPropRowFlagFall(SnowProp* prop);
void SnowPropRowFlagFade(SnowProp* prop);

void SnowPropObstacle(SnowProp* prop) {
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(2, SNOW_SFX_KNOCK_AWAY, 0);
        }
        prop->init.update = SNOW_PROP_AFTER_HIT;
    }
}

#ifndef SNOW_SECOND_COURSE
void SnowPropObstacleFade(SnowProp* prop) {
    if (prop->timer++ > SNOW_FADE_DELAY && prop->fade++ > SNOW_FADE_FRAMES) {
        prop->active = 0;
    }
}

void SnowPropBalloonBob(SnowProp* prop) {
    if (prop->hitFlags) {
        prop->active = 0;
        SnowPlaySfx(3, SNOW_SFX_BALLOON, 0);
        g_SnowBalloonCount += g_SnowBalloonPoints[prop->init.param[0]];
    } else {
        s16 t = prop->timer++;
        prop->init.model = ((t >> 3) & 3) + SNOW_BALLOON_MODEL;
        prop->init.pos.vy += rsin(t << 5) * 2;
        if (abs(g_SnowHitSection - prop->section) < 2) {
            prop->init.update = SnowPropFloat;
        }
    }
}
#else
void SnowPropBalloonCollect(SnowProp* prop) {
    s16 phase;
    s32 diff;

    if (prop->hitFlags) {
        prop->active = 0;
        SnowPlaySfx(3, SNOW_SFX_BALLOON, 0);
        switch (prop->init.param[0]) {
            case SNOW_BALLOON_RING:
                SnowSpawnBonusRing();
                g_SnowTimeTrial = 1;
                break;
            case SNOW_BALLOON_STARS:
                SnowSpawnBonusStars();
                g_SnowDoublePush = 1;
                break;
            default:
                g_SnowBalloonScore += g_SnowBalloonPoints[prop->init.param[0]];
                break;
        }
    } else {
        phase = prop->timer++;
        prop->init.model = ((phase >> 3) & 3) + SNOW_BALLOON_MODEL;
        prop->init.pos.vy += rsin(phase << 5) << 1;
        if (g_SnowHitSection) {
            diff = g_SnowHitSection - prop->section;
            if (diff < 0) {
                diff = -diff;
            }
            if (diff < 2) {
                prop->init.update = SnowPropFloat;
                g_SnowHitSection = 0;
            }
        }
    }
}
#endif

void SnowPropFloat(SnowProp* prop) {
    if (prop->bounces++ > SNOW_BALLOON_TIME) {
        if (prop->fade++ > SNOW_FADE_FRAMES) {
            prop->active = 0;
            return;
        }
    }
    prop->init.model = (((u16)prop->timer++ >> 3) & 3) + SNOW_BALLOON_MODEL;
    prop->init.pos.vy += prop->velocity.vy;
    prop->velocity.vy -= 2048;
}

#ifndef SNOW_SECOND_COURSE
void SnowPropHitToSink(SnowProp* prop) {
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            prop->init.update = SnowPropRowFlagFall;
            SnowPlaySfx(1, SNOW_SFX_KNOCK_AWAY, 0x7F);
        } else {
            prop->init.update = SnowPropRowFlagFade;
        }
    }
}

void SnowPropRowFlagFall(SnowProp* prop) {
    prop->init.rot.vx += rsin(prop->timer++ >> 1) >> 2;
    prop->init.rot.pad = 0;
    if (prop->init.rot.vx > 0x480) {
        prop->init.update = SnowPropRowFlagFade;
    }
}

void SnowPropRowFlagFade(SnowProp* prop) {
    if (prop->phase++ > SNOW_FADE_DELAY && prop->fade++ > SNOW_FADE_FRAMES) {
        prop->active = 0;
    }
}
#endif
