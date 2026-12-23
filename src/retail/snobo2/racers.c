//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"
#include "../snobo/tmd.h"

// Where those who cross the course start to turn, and where they leave it: X in whole world units.
#define SNOW_COURSE_MIDDLE 0xF0364
#define SNOW_COURSE_EDGE_LEFT 0xEFDE6
#define SNOW_COURSE_EDGE_RIGHT 0xF08E5

void SnowSkierAcross(SnowProp* prop);
inline void SnowSkierCrash(SnowProp* prop);
void SnowSkierTumble(SnowProp* prop);
void SnowRacerLeave(SnowProp* prop);
void SnowSkierRace(SnowProp* prop);
void SnowSkierSlip(SnowProp* prop);
void SnowBoarderAcross(SnowProp* prop);
void SnowBoarderCrash(SnowProp* prop);
void SnowBoarderTumble(SnowProp* prop);
void SnowBoarderRace(SnowProp* prop);
void SnowBoarderSlip(SnowProp* prop);
void SnowSkisFall(SnowProp* prop);
void SnowSkierAcrossWait(SnowProp* prop);
void SnowStuckSkier(SnowProp* prop);
void SnowSkierWait(SnowProp* prop);
void SnowBoarderAcrossWait(SnowProp* prop);
void SnowBoardFall(SnowProp* prop);
void SnowBoarderWait(SnowProp* prop);

SnowPropInit g_SnowSkierAcrossInit =
    SNOW_PROP_TILTED(SNOW_MODEL_SKIER, SNOW_MODEL_SKIER_2, 0, SNOW_DRAW_G3, 0, 0x80, 0x60,
                     SNOW_HITS(0, 0, SNOW_EFFECT_FALL, SNOW_STATE_CRASH), -170, SnowSkierAcrossWait);
SnowPropInit g_SnowStuckSkierInit =
    SNOW_PROP_TILTED(SNOW_MODEL_STUCK, 0, 0, SNOW_DRAW_G3, 0x40, 0x40, 0x40,
                     SNOW_HITS(0, 0, SNOW_STATE_CRASH, SNOW_STATE_CRASH), -170, SnowStuckSkier);
u16 g_SnowStuckSkierModels[4] = {SNOW_MODEL_STUCK, SNOW_MODEL_STUCK + 1, SNOW_MODEL_STUCK, SNOW_MODEL_STUCK + 2};
SnowPropInit g_SnowSkierInit = SNOW_PROP_TILTED(SNOW_MODEL_SKIER, SNOW_MODEL_SKIER_2, 0, SNOW_DRAW_G3, 0, 0x80, 0x60,
                                                SNOW_HITS(0, 0, SNOW_EFFECT_FALL, SNOW_STATE_CRASH), -170, SnowSkierWait);
SnowPropInit g_SnowBoarderAcrossInit =
    SNOW_PROP_TILTED(SNOW_MODEL_BOARDER, SNOW_MODEL_BOARDER_2, 0, SNOW_DRAW_G3, 0, 0x80, 0x60,
                     SNOW_HITS(0, 0, SNOW_EFFECT_FALL, SNOW_STATE_CRASH), -170, SnowBoarderAcrossWait);
SnowPropInit g_SnowLostBoardInit = SNOW_PROP(SNOW_MODEL_BOARD, 0, 0, SNOW_DRAW_G3, 0, 0, 0, SNOW_HITS(0, 0, 0, 0), SnowBoardFall);
SnowPropInit g_SnowBoarderInit =
    SNOW_PROP_TILTED(SNOW_MODEL_BOARDER, SNOW_MODEL_BOARDER_2, 0, SNOW_DRAW_G3, 0, 0x80, 0x60,
                     SNOW_HITS(0, 0, SNOW_EFFECT_FALL, SNOW_STATE_CRASH), -170, SnowBoarderWait);

// Starts when the rider comes near, at half the speed of the rider down the course.
static inline void SnowStartAcross(SnowProp* prop, s32 boarder) {
    s32 speed;

    if (prop->init.pos.vz - g_SnowRider.position.vz <= SNOW_UNITS(1792)) {
        speed = g_SnowRider.velocity.vz >> 1;
        if (speed < 0x8000) {
            speed = 0x8000;
        }
        prop->velocity.vz = speed;
        if (prop->timer) {
            speed = -speed;
        }
        prop->init.hitRadius = 0x40;
        prop->velocity.vx = speed;
        prop->fade = 0;
        prop->init.update = boarder ? SnowBoarderAcross : SnowSkierAcross;
    }
}

// Starts when the rider comes near, at the same speed.
static inline void SnowStartRace(SnowProp* prop, s32 boarder) {
    s32 speed;

    if (prop->init.pos.vz - g_SnowRider.position.vz <= SNOW_UNITS(512)) {
        prop->fade = 0;
        speed = g_SnowRider.velocity.vz;
        prop->init.hitRadius = 0x40;
        prop->init.update = boarder ? SnowBoarderRace : SnowSkierRace;
        prop->velocity.vz = speed;
    }
}

// Slows down ahead of the rider and speeds up behind. While the rider is fast, the racer stays within 128 units behind
// and 4096 units ahead.
static inline s32 SnowKeepUp(SnowProp* prop) {
    s32 riderZ;
    s32 last;
    s32 speed;
    s32 z;
    s32 lead;

    riderZ = g_SnowRider.position.vz;
    last = prop->velocity.vz;
    if (riderZ < prop->init.pos.vz) {
        z = last - 0x400;
    } else {
        z = last + 0x800;
    }
    if (z < 0x4000) {
        z = 0x4000;
    }
    speed = z;
    prop->velocity.vz = z;
    z = prop->init.pos.vz + prop->velocity.vz;
    lead = riderZ - z;
    if (g_SnowRider.speed > 0x200) {
        if (lead > SNOW_UNITS(128)) {
            z = riderZ - SNOW_UNITS(128);
            if (speed < g_SnowRider.velocity.vz) {
                prop->velocity.vz = g_SnowRider.velocity.vz;
            }
        } else if (lead < -SNOW_UNITS(4096)) {
            z = riderZ + SNOW_UNITS(4096);
        }
    }
    prop->init.pos.vz = z;
    prop->init.pos.vy = SNOW_SLOPE_Y(z);
    return z;
}

// Loses the balance: turns faster and faster and falls.
static inline void SnowSlip(SnowProp* prop, s32 boarder) {
    s16 spin;

    prop->timer += 0x10;
    prop->init.pos.vx += rcos(prop->timer) * 8;
    prop->init.rot.pad = 0;
    prop->init.pos.vz += prop->velocity.vz;
    prop->init.pos.vy = SNOW_SLOPE_Y(prop->init.pos.vz);
    spin = prop->bounces + 8;
    prop->bounces = spin;
    prop->init.rot.vy = spin + prop->init.rot.vy;
    if (prop->phase++ > 30) {
        prop->velocity.vy = -0x20000;
        prop->init.hitRadius = 0;
        prop->init.update = boarder ? SnowBoarderTumble : SnowSkierTumble;
    }
}

void SnowSpawnSkierAcross(s16 section, SnowSpot* spot) {
    SnowProp* prop;

    if (!g_SnowTimeTrial) {
        SnowPlaceInit(&g_SnowSkierAcrossInit, section, spot);
        prop = SnowSpawnPropAs(section, &g_SnowSkierAcrossInit, SNOW_PROP_KEPT);
        prop->fade = -1;
        prop->timer = ((u16)spot->angle >> 11 ^ 1) & 1;
    }
}

void SnowSkierAcrossWait(SnowProp* prop) {
    SnowStartAcross(prop, 0);
}

// Crosses the course and leaves it over the edge.
void SnowSkierAcross(SnowProp* prop) {
    s32 x;
    s32 z;

    if (prop->hitFlags) {
        SnowSkierCrash(prop);
        return;
    }
    x = (g_SnowRider.position.vz - prop->init.pos.vz) >> 12;
    if (x > 0x200) {
        prop->active = 0;
        return;
    }
    prop->init.pos.vx += prop->velocity.vx;
    z = prop->init.pos.vz += prop->velocity.vz;
    x = (u32)prop->init.pos.vx >> 12;
    prop->init.pos.vy = SNOW_SLOPE_Y(z);
    if (prop->timer) {
        if (x < SNOW_COURSE_MIDDLE) {
            prop->init.rot.pad = 0;
            prop->velocity.vy = -0x10000;
            prop->init.rot.vy += 0x80;
            if (x < SNOW_COURSE_EDGE_LEFT) {
                prop->init.update = SnowRacerLeave;
#ifndef SNOW_JAPAN
                prop->init.model = SNOW_MODEL_SKIER_THROWN;
                prop->init.subModel = SNOW_MODEL_SKIER_THROWN_2;
#endif
            }
        }
    } else {
        if (x > SNOW_COURSE_MIDDLE) {
            prop->init.rot.pad = 0;
            prop->velocity.vy = -0x10000;
            prop->init.rot.vy -= 0x80;
            if (x > SNOW_COURSE_EDGE_RIGHT) {
                prop->init.update = SnowRacerLeave;
#ifndef SNOW_JAPAN
                prop->init.model = SNOW_MODEL_SKIER_THROWN;
                prop->init.subModel = SNOW_MODEL_SKIER_THROWN_2;
#endif
            }
        }
    }
}

// Knocks the racer down. A boarder who slips is hit like a skier too.
inline void SnowSkierCrash(SnowProp* prop) {
    prop->init.hitRadius = 0;
    prop->velocity.vx = prop->hitVx * 3 / 4;
    prop->velocity.vy = -0x20000;
    prop->velocity.vz = prop->hitVz * 3 / 4;
    prop->init.update = SnowSkierTumble;
    SnowPlaySfx(3, SNOW_SFX_BUMP, 0);
}

// Flies through the air and gets stuck in the snow head first.
void SnowSkierTumble(SnowProp* prop) {
    s32 y;
    s32 z;
    s32 ground;
    s32 ahead;

    if ((g_SnowRider.position.vz - prop->init.pos.vz) >> 12 > 0x200) {
        prop->active = 0;
        return;
    }
    prop->init.model = SNOW_MODEL_SKIER_THROWN;
    prop->init.subModel = SNOW_MODEL_SKIER_THROWN_2;
    prop->init.pos.vx += prop->velocity.vx;
    z = prop->init.pos.vz += prop->velocity.vz;
    prop->velocity.vy += SNOW_GRAVITY;
    y = prop->velocity.vy + prop->init.pos.vy;
    ground = SNOW_SLOPE_Y(z);
    if (prop->velocity.vy > 0 && ground - SNOW_UNITS(64) < y) {
        y = ground;
        prop->init.model = SNOW_MODEL_SKIS;
        prop->init.rot.vy = 0x200;
        prop->init.update = SnowSkisFall;
        prop->velocity.vy = -0x20000;
        prop->init.subModel = 0;
        prop->timer = 0;
        prop->velocity.vx >>= 1;
        prop->velocity.vz >>= 1;
        g_SnowStuckSkierInit.pos.vx = prop->init.pos.vx;
        g_SnowStuckSkierInit.pos.vy = y;
        g_SnowStuckSkierInit.pos.vz = prop->init.pos.vz;
        SnowSpawnPropAs(SNOW_SECTION_AT(prop->init.pos.vz), &g_SnowStuckSkierInit, SNOW_PROP_ACTIVE);
        ahead = prop->init.pos.vz - g_SnowRider.position.vz;
        if ((u32)((ahead >> 12) - 1) < 0xFFF) {
            SnowPlaySfx(4, SNOW_SFX_THUD, 127 - (ahead >> 17));
        }
    }
    prop->init.pos.vy = y;
    if (prop->phase++ < 64) {
        prop->init.rot.pad = 0;
        prop->init.rot.vx -= 0x20;
    }
}

void SnowSkisFall(SnowProp* prop) {
    if (prop->timer++ > SNOW_FADE_DELAY && prop->fade++ > SNOW_FADE_FRAMES) {
        prop->active = 0;
        return;
    }
    prop->init.rot.pad = 0;
    prop->init.pos.vx += prop->velocity.vx;
    prop->velocity.vy += SNOW_GRAVITY;
    prop->init.pos.vy = prop->velocity.vy + prop->init.pos.vy;
    prop->init.pos.vz += prop->velocity.vz;
    prop->init.rot.vx -= 0x200;
}

// Only the legs show, kicking.
void SnowStuckSkier(SnowProp* prop) {
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(3, SNOW_SFX_BUMP, 0);
        }
        prop->timer = 0;
        prop->init.update = SnowPropFallen;
    }
    prop->init.model = g_SnowStuckSkierModels[(prop->timer++ >> 2) & 3];
}

void SnowRacerLeave(SnowProp* prop) {
    s32 speed;
    s32 y;
    s32 z;
    s32 ground;

    if ((g_SnowRider.position.vz - prop->init.pos.vz) >> 12 > 0x200) {
        prop->active = 0;
        return;
    }
#ifdef SNOW_JAPAN
    prop->init.model = SNOW_MODEL_SKIER_THROWN;
    prop->init.subModel = SNOW_MODEL_SKIER_THROWN_2;
#endif
    prop->init.pos.vx += prop->velocity.vx;
    z = prop->init.pos.vz += prop->velocity.vz;
    ground = SNOW_SLOPE_Y(z);
    speed = prop->velocity.vy + SNOW_GRAVITY;
    prop->velocity.vy = speed;
    y = speed + prop->init.pos.vy;
    if (speed > 0 && ground - SNOW_UNITS(64) < y) {
        prop->active = 0;
        return;
    }
    prop->init.pos.vy = y;
    prop->init.rot.pad = 0;
    prop->init.rot.vx -= 0x40;
}

void SnowSpawnSkier(s16 section, SnowRacerSpot* spot) {
    SnowProp* prop;

    if (!g_SnowTimeTrial) {
        SnowPlaceInit(&g_SnowSkierInit, section, &spot->spot);
        prop = SnowSpawnPropAs(section, &g_SnowSkierInit, SNOW_PROP_KEPT);
        prop->timer = spot->phase;
        prop->init.param[0] = (spot->distance << 12) + prop->init.pos.vz;
        prop->fade = -1;
    }
}

void SnowSkierWait(SnowProp* prop) {
    SnowStartRace(prop, 0);
}

// Keeps close to the rider until the end of the race.
void SnowSkierRace(SnowProp* prop) {
    s32 z;

    if (prop->hitFlags) {
        SnowSkierCrash(prop);
        return;
    }
    z = SnowKeepUp(prop);
    prop->timer += 16;
    prop->init.pos.vx += rcos(prop->timer) * 16;
    if (prop->init.param[0] < z) {
        prop->phase = 0;
        prop->init.update = SnowSkierSlip;
    }
}

void SnowSkierSlip(SnowProp* prop) {
    if (prop->hitFlags) {
        SnowSkierCrash(prop);
        return;
    }
    SnowSlip(prop, 0);
}

void SnowSpawnBoarderAcross(s16 section, SnowSpot* spot) {
    SnowProp* prop;

    if (!g_SnowTimeTrial) {
        SnowPlaceInit(&g_SnowBoarderAcrossInit, section, spot);
        prop = SnowSpawnPropAs(section, &g_SnowBoarderAcrossInit, SNOW_PROP_KEPT);
        prop->fade = -1;
        prop->timer = ((u16)spot->angle >> 11 ^ 1) & 1;
    }
}

void SnowBoarderAcrossWait(SnowProp* prop) {
    SnowStartAcross(prop, 1);
}

// Crosses the course and leaves it over the edge.
void SnowBoarderAcross(SnowProp* prop) {
    s32 x;
    s32 z;

    if (prop->hitFlags) {
        SnowBoarderCrash(prop);
        return;
    }
    x = (g_SnowRider.position.vz - prop->init.pos.vz) >> 12;
    if (x > 0x200) {
        prop->active = 0;
        return;
    }
    prop->init.pos.vx += prop->velocity.vx;
    z = prop->init.pos.vz += prop->velocity.vz;
    x = (u32)prop->init.pos.vx >> 12;
    prop->init.pos.vy = SNOW_SLOPE_Y(z);
    if (prop->timer) {
        if (x < SNOW_COURSE_MIDDLE) {
            prop->init.rot.pad = 0;
            prop->velocity.vy = -0x10000;
            prop->init.rot.vy += 0x80;
            if (x < SNOW_COURSE_EDGE_LEFT) {
                prop->init.update = SnowRacerLeave;
            }
        }
    } else {
        if (x > SNOW_COURSE_MIDDLE) {
            prop->init.rot.pad = 0;
            prop->velocity.vy = -0x10000;
            prop->init.rot.vy -= 0x80;
            if (x > SNOW_COURSE_EDGE_RIGHT) {
                prop->init.update = SnowRacerLeave;
            }
        }
    }
}

// The board comes off and flies on alone.
void SnowBoarderCrash(SnowProp* prop) {
    SnowProp* board;

    g_SnowLostBoardInit.pos.vx = prop->init.pos.vx;
    g_SnowLostBoardInit.pos.vy = prop->init.pos.vy;
    g_SnowLostBoardInit.pos.vz = prop->init.pos.vz;
    g_SnowLostBoardInit.rot.vx = prop->init.rot.vx;
    g_SnowLostBoardInit.rot.vy = prop->init.rot.vy;
    board = SnowSpawnPropAs(g_SnowCurSec, &g_SnowLostBoardInit, SNOW_PROP_ACTIVE);
    board->velocity.vx = prop->velocity.vx * 4 / 5;
    board->velocity.vy = -0x22000;
    board->velocity.vz = prop->velocity.vz * 4 / 5;
    prop->hitFlags = 0;
    prop->velocity.vx = prop->hitVx * 3 / 4;
    prop->velocity.vy = -0x20000;
    prop->velocity.vz = prop->hitVz * 3 / 4;
    prop->init.model = SNOW_MODEL_RUNNER;
    prop->init.subModel = SNOW_MODEL_LEGS_THROWN;
    prop->init.hitRadius = 0;
    prop->init.update = SnowBoarderTumble;
    SnowPlaySfx(3, SNOW_SFX_BUMP, 0);
}

void SnowBoarderTumble(SnowProp* prop) {
    s32 speed;
    s32 y;
    s32 z;
    s32 ground;
    s32 ahead;

    if ((g_SnowRider.position.vz - prop->init.pos.vz) >> 12 > 0x200) {
        prop->active = 0;
        return;
    }
    prop->init.pos.vx += prop->velocity.vx;
    z = prop->init.pos.vz += prop->velocity.vz;
    ground = SNOW_SLOPE_Y(z);
    speed = prop->velocity.vy + SNOW_GRAVITY;
    prop->velocity.vy = speed;
    y = speed + prop->init.pos.vy;
    if (speed > 0 && ground - SNOW_UNITS(64) < y) {
        prop->active = SNOW_PROP_ACTIVE;
        prop->init.model = SNOW_MODEL_STUCK;
        prop->init.subModel = 0;
        prop->init.hitRadius = 0x40;
        prop->init.pos.vy = ground;
        prop->init.rot.vx = -0xAA;
        prop->init.rot.vy = 0;
        prop->init.rot.pad = 0;
        prop->init.hitAbove = prop->init.hitBelow = 0x40;
        prop->init.update = SnowStuckSkier;
        prop->init.hitState[2] = prop->init.hitState[3] = SNOW_STATE_CRASH;
        prop->section = SNOW_SECTION_AT(prop->init.pos.vz);
        ahead = prop->init.pos.vz - g_SnowRider.position.vz;
        if ((u32)((ahead >> 12) - 1) < 0xFFF) {
            SnowPlaySfx(4, SNOW_SFX_THUD, 127 - (ahead >> 17));
        }
    } else {
        prop->init.pos.vy = y;
        if (prop->phase++ < 64) {
            prop->init.rot.pad = 0;
            prop->init.rot.vx -= 0x20;
        }
    }
}

void SnowBoardFall(SnowProp* prop) {
    if (prop->timer++ > SNOW_FADE_DELAY && prop->fade++ > SNOW_FADE_FRAMES) {
        prop->active = 0;
    }
    prop->init.rot.pad = 0;
    prop->init.pos.vx += prop->velocity.vx;
    prop->velocity.vy += SNOW_GRAVITY;
    prop->init.pos.vy = prop->velocity.vy + prop->init.pos.vy;
    prop->init.pos.vz += prop->velocity.vz;
    prop->init.rot.vx -= 0x200;
}

void SnowSpawnBoarder(s16 section, SnowRacerSpot* spot) {
    SnowProp* prop;

    if (!g_SnowTimeTrial) {
        SnowPlaceInit(&g_SnowBoarderInit, section, &spot->spot);
        prop = SnowSpawnPropAs(section, &g_SnowBoarderInit, SNOW_PROP_KEPT);
        prop->timer = spot->phase;
        prop->init.param[0] = (spot->distance << 12) + prop->init.pos.vz;
        prop->fade = -1;
    }
}

void SnowBoarderWait(SnowProp* prop) {
    SnowStartRace(prop, 1);
}

// Keeps close to the rider until the end of the race.
void SnowBoarderRace(SnowProp* prop) {
    s32 z;

    if (prop->hitFlags) {
        SnowBoarderCrash(prop);
        return;
    }
    z = SnowKeepUp(prop);
    prop->timer += 32;
    prop->init.pos.vx += rcos(prop->timer) * 32;
    if (prop->init.param[0] < z) {
        prop->phase = 0;
        prop->init.update = SnowBoarderSlip;
    }
}

void SnowBoarderSlip(SnowProp* prop) {
    if (prop->hitFlags) {
        SnowSkierCrash(prop);
        return;
    }
    SnowSlip(prop, 1);
}
