//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"
#include "../snobo/tmd.h"

void SnowSkierAcross(SnowProp* prop);
void SnowSkierCrash(SnowProp* prop);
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
    SNOW_PROP_TILTED(0xD1, 0xD2, 0, SNOW_DRAW_G3, 0, 0x80, 0x60,
                     SNOW_HITS(0, 0, SNOW_HIT_FALL, SNOW_STATE_CRASH), -170, SnowSkierAcrossWait);
SnowPropInit g_SnowStuckSkierInit =
    SNOW_PROP_TILTED(0xD5, 0, 0, SNOW_DRAW_G3, 0x40, 0x40, 0x40,
                     SNOW_HITS(0, 0, SNOW_STATE_CRASH, SNOW_STATE_CRASH), -170, SnowStuckSkier);
u16 g_SnowStuckSkierModels[4] = {0xD5, 0xD6, 0xD5, 0xD7};
SnowPropInit g_SnowSkierInit = SNOW_PROP_TILTED(0xD1, 0xD2, 0, SNOW_DRAW_G3, 0, 0x80, 0x60,
                                                SNOW_HITS(0, 0, SNOW_HIT_FALL, SNOW_STATE_CRASH), -170, SnowSkierWait);
SnowPropInit g_SnowBoarderAcrossInit =
    SNOW_PROP_TILTED(0xDF, 0xE0, 0, SNOW_DRAW_G3, 0, 0x80, 0x60,
                     SNOW_HITS(0, 0, SNOW_HIT_FALL, SNOW_STATE_CRASH), -170, SnowBoarderAcrossWait);
SnowPropInit g_SnowLostBoardInit = SNOW_PROP(0xE1, 0, 0, SNOW_DRAW_G3, 0, 0, 0, SNOW_HITS(0, 0, 0, 0), SnowBoardFall);
SnowPropInit g_SnowBoarderInit =
    SNOW_PROP_TILTED(0xDF, 0xE0, 0, SNOW_DRAW_G3, 0, 0x80, 0x60,
                     SNOW_HITS(0, 0, SNOW_HIT_FALL, SNOW_STATE_CRASH), -170, SnowBoarderWait);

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
    s32 speed;

    if (prop->init.pos.z - g_SnowRider.position.vz <= 0x700000) {
        speed = g_SnowRider.velocityZ >> 1;
        if (speed < 0x8000) {
            speed = 0x8000;
        }
        prop->velZ = speed;
        if (prop->timer) {
            speed = -speed;
        }
        prop->init.hitRadius = 0x40;
        prop->velX = speed;
        prop->fade = 0;
        prop->init.update = SnowSkierAcross;
    }
}

// Crosses the course and leaves it over the edge.
void SnowSkierAcross(SnowProp* prop) {
    s32 x;
    s32 z;

    if (prop->hitFlags) {
        SnowSkierCrash(prop);
        return;
    }
    x = (g_SnowRider.position.vz - prop->init.pos.z) >> 12;
    if (x > 0x200) {
        prop->active = 0;
        return;
    }
    prop->init.pos.x += prop->velX;
    z = prop->init.pos.z += prop->velZ;
    x = (u32)prop->init.pos.x >> 12;
    prop->init.pos.y = SNOW_SLOPE_Y(z);
    if (prop->timer) {
        if (x < 0xF0364) {
            prop->init.rot.pad = 0;
            prop->velY = -0x10000;
            prop->init.rot.vy += 0x80;
            if (x < 0xEFDE6) {
                prop->init.update = SnowRacerLeave;
#ifndef SNOW_JAPAN
                prop->init.model = 0xD3;
                prop->init.subModel = 0xD4;
#endif
            }
        }
    } else {
        if (x > 0xF0364) {
            prop->init.rot.pad = 0;
            prop->velY = -0x10000;
            prop->init.rot.vy -= 0x80;
            if (x > 0xF08E5) {
                prop->init.update = SnowRacerLeave;
#ifndef SNOW_JAPAN
                prop->init.model = 0xD3;
                prop->init.subModel = 0xD4;
#endif
            }
        }
    }
}

void SnowSkierCrash(SnowProp* prop) {
    prop->init.hitRadius = 0;
    prop->velX = prop->hitVx * 3 / 4;
    prop->velY = -0x20000;
    prop->velZ = prop->hitVz * 3 / 4;
    prop->init.update = SnowSkierTumble;
    SnowPlaySfx(3, SNOW_SFX_BUMP, 0);
}

// Flies through the air and gets stuck in the snow head first.
void SnowSkierTumble(SnowProp* prop) {
    s32 y;
    s32 z;
    s32 ground;
    s32 ahead;

    if ((g_SnowRider.position.vz - prop->init.pos.z) >> 12 > 0x200) {
        prop->active = 0;
        return;
    }
    prop->init.model = 0xD3;
    prop->init.subModel = 0xD4;
    prop->init.pos.x += prop->velX;
    z = prop->init.pos.z += prop->velZ;
    prop->velY += 0x1000;
    y = prop->velY + prop->init.pos.y;
    ground = SNOW_SLOPE_Y(z);
    if (prop->velY > 0 && ground - 0x40000 < y) {
        y = ground;
        prop->init.model = 0xE2;
        prop->init.rot.vy = 0x200;
        prop->init.update = SnowSkisFall;
        prop->velY = -0x20000;
        prop->init.subModel = 0;
        prop->timer = 0;
        prop->velX >>= 1;
        prop->velZ >>= 1;
        g_SnowStuckSkierInit.pos.x = prop->init.pos.x;
        g_SnowStuckSkierInit.pos.y = y;
        g_SnowStuckSkierInit.pos.z = prop->init.pos.z;
        SnowSpawnPropAs(SNOW_SECTION_AT(prop->init.pos.z), &g_SnowStuckSkierInit, SNOW_PROP_ACTIVE);
        ahead = prop->init.pos.z - g_SnowRider.position.vz;
        if ((u32)((ahead >> 12) - 1) < 0xFFF) {
            SnowPlaySfx(4, SNOW_SFX_THUD, 127 - (ahead >> 17));
        }
    }
    prop->init.pos.y = y;
    if (prop->phase++ < 64) {
        prop->init.rot.pad = 0;
        prop->init.rot.vx -= 0x20;
    }
}

void SnowSkisFall(SnowProp* prop) {
    if (prop->timer++ > 60 && prop->fade++ > 30) {
        prop->active = 0;
        return;
    }
    prop->init.rot.pad = 0;
    prop->init.pos.x += prop->velX;
    prop->velY += 0x1000;
    prop->init.pos.y = prop->velY + prop->init.pos.y;
    prop->init.pos.z += prop->velZ;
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

    if ((g_SnowRider.position.vz - prop->init.pos.z) >> 12 > 0x200) {
        prop->active = 0;
        return;
    }
#ifdef SNOW_JAPAN
    prop->init.model = 0xD3;
    prop->init.subModel = 0xD4;
#endif
    prop->init.pos.x += prop->velX;
    z = prop->init.pos.z += prop->velZ;
    ground = SNOW_SLOPE_Y(z);
    speed = prop->velY + 0x1000;
    prop->velY = speed;
    y = speed + prop->init.pos.y;
    if (speed > 0 && ground - 0x40000 < y) {
        prop->active = 0;
        return;
    }
    prop->init.pos.y = y;
    prop->init.rot.pad = 0;
    prop->init.rot.vx -= 0x40;
}

void SnowSpawnSkier(s16 section, SnowRacerSpot* spot) {
    SnowProp* prop;

    if (!g_SnowTimeTrial) {
        SnowPlaceInit(&g_SnowSkierInit, section, (SnowSpot*)spot);
        prop = SnowSpawnPropAs(section, &g_SnowSkierInit, SNOW_PROP_KEPT);
        prop->timer = spot->phase;
        prop->init.param[0] = (spot->distance << 12) + prop->init.pos.z;
        prop->fade = -1;
    }
}

void SnowSkierWait(SnowProp* prop) {
    s32 speed;

    if (prop->init.pos.z - g_SnowRider.position.vz <= 0x200000) {
        prop->fade = 0;
        speed = g_SnowRider.velocityZ;
        prop->init.hitRadius = 0x40;
        prop->init.update = SnowSkierRace;
        prop->velZ = speed;
    }
}

// Keeps close to the rider until the end of the race.
void SnowSkierRace(SnowProp* prop) {
    s32 riderZ;
    s32 last;
    s32 speed;
    s32 z;
    s32 lead;

    if (prop->hitFlags) {
        prop->init.hitRadius = 0;
        prop->velX = prop->hitVx * 3 / 4;
        prop->velY = -0x20000;
        prop->velZ = prop->hitVz * 3 / 4;
        prop->init.update = SnowSkierTumble;
        SnowPlaySfx(3, SNOW_SFX_BUMP, 0);
        return;
    }
    riderZ = g_SnowRider.position.vz;
    last = prop->velZ;
    if (riderZ < prop->init.pos.z) {
        z = last - 0x400;
    } else {
        z = last + 0x800;
    }
    if (z < 0x4000) {
        z = 0x4000;
    }
    speed = z;
    prop->velZ = z;
    z = prop->init.pos.z + prop->velZ;
    lead = riderZ - z;
    if (g_SnowRider.speed > 0x200) {
        if (lead > 0x80000) {
            z = riderZ - 0x80000;
            if (speed < g_SnowRider.velocityZ) {
                prop->velZ = g_SnowRider.velocityZ;
            }
        } else if (lead < -0x1000000) {
            z = riderZ + 0x1000000;
        }
    }
    prop->init.pos.z = z;
    prop->init.pos.y = SNOW_SLOPE_Y(z);
    prop->timer += 16;
    prop->init.pos.x += rcos(prop->timer) * 16;
    if (prop->init.param[0] < z) {
        prop->phase = 0;
        prop->init.update = SnowSkierSlip;
    }
}

void SnowSkierSlip(SnowProp* prop) {
    s16 spin;

    if (prop->hitFlags) {
        prop->init.hitRadius = 0;
        prop->velX = prop->hitVx * 3 / 4;
        prop->velY = -0x20000;
        prop->velZ = prop->hitVz * 3 / 4;
        prop->init.update = SnowSkierTumble;
        SnowPlaySfx(3, SNOW_SFX_BUMP, 0);
        return;
    }
    prop->timer += 0x10;
    prop->init.pos.x += rcos(prop->timer) * 8;
    prop->init.rot.pad = 0;
    prop->init.pos.z += prop->velZ;
    prop->init.pos.y = SNOW_SLOPE_Y(prop->init.pos.z);
    spin = prop->bounces + 8;
    prop->bounces = spin;
    prop->init.rot.vy = spin + prop->init.rot.vy;
    if (prop->phase++ > 30) {
        prop->velY = -0x20000;
        prop->init.hitRadius = 0;
        prop->init.update = SnowSkierTumble;
    }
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
    s32 speed;

    if (prop->init.pos.z - g_SnowRider.position.vz <= 0x700000) {
        speed = g_SnowRider.velocityZ >> 1;
        if (speed < 0x8000) {
            speed = 0x8000;
        }
        prop->velZ = speed;
        if (prop->timer) {
            speed = -speed;
        }
        prop->init.hitRadius = 0x40;
        prop->velX = speed;
        prop->fade = 0;
        prop->init.update = SnowBoarderAcross;
    }
}

// Crosses the course and leaves it over the edge.
void SnowBoarderAcross(SnowProp* prop) {
    s32 x;
    s32 z;

    if (prop->hitFlags) {
        SnowBoarderCrash(prop);
        return;
    }
    x = (g_SnowRider.position.vz - prop->init.pos.z) >> 12;
    if (x > 0x200) {
        prop->active = 0;
        return;
    }
    prop->init.pos.x += prop->velX;
    z = prop->init.pos.z += prop->velZ;
    x = (u32)prop->init.pos.x >> 12;
    prop->init.pos.y = SNOW_SLOPE_Y(z);
    if (prop->timer) {
        if (x < 0xF0364) {
            prop->init.rot.pad = 0;
            prop->velY = -0x10000;
            prop->init.rot.vy += 0x80;
            if (x < 0xEFDE6) {
                prop->init.update = SnowRacerLeave;
            }
        }
    } else {
        if (x > 0xF0364) {
            prop->init.rot.pad = 0;
            prop->velY = -0x10000;
            prop->init.rot.vy -= 0x80;
            if (x > 0xF08E5) {
                prop->init.update = SnowRacerLeave;
            }
        }
    }
}

// The board comes off and flies on alone.
void SnowBoarderCrash(SnowProp* prop) {
    SnowProp* board;

    g_SnowLostBoardInit.pos.x = prop->init.pos.x;
    g_SnowLostBoardInit.pos.y = prop->init.pos.y;
    g_SnowLostBoardInit.pos.z = prop->init.pos.z;
    g_SnowLostBoardInit.rot.vx = prop->init.rot.vx;
    g_SnowLostBoardInit.rot.vy = prop->init.rot.vy;
    board = SnowSpawnPropAs(g_SnowCurSec, &g_SnowLostBoardInit, SNOW_PROP_ACTIVE);
    board->velX = prop->velX * 4 / 5;
    board->velY = -0x22000;
    board->velZ = prop->velZ * 4 / 5;
    prop->hitFlags = 0;
    prop->velX = prop->hitVx * 3 / 4;
    prop->velY = -0x20000;
    prop->velZ = prop->hitVz * 3 / 4;
    prop->init.model = 0xC9;
    prop->init.subModel = 0xD0;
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

    if ((g_SnowRider.position.vz - prop->init.pos.z) >> 12 > 0x200) {
        prop->active = 0;
        return;
    }
    prop->init.pos.x += prop->velX;
    z = prop->init.pos.z += prop->velZ;
    ground = SNOW_SLOPE_Y(z);
    speed = prop->velY + 0x1000;
    prop->velY = speed;
    y = speed + prop->init.pos.y;
    if (speed > 0 && ground - 0x40000 < y) {
        prop->active = SNOW_PROP_ACTIVE;
        prop->init.model = 0xD5;
        prop->init.subModel = 0;
        prop->init.hitRadius = 0x40;
        prop->init.pos.y = ground;
        prop->init.rot.vx = -0xAA;
        prop->init.rot.vy = 0;
        prop->init.rot.pad = 0;
        prop->init.hitAbove = prop->init.hitBelow = 0x40;
        prop->init.update = SnowStuckSkier;
        prop->init.hitState[2] = prop->init.hitState[3] = SNOW_STATE_CRASH;
        prop->section = SNOW_SECTION_AT(prop->init.pos.z);
        ahead = prop->init.pos.z - g_SnowRider.position.vz;
        if ((u32)((ahead >> 12) - 1) < 0xFFF) {
            SnowPlaySfx(4, SNOW_SFX_THUD, 127 - (ahead >> 17));
        }
    } else {
        prop->init.pos.y = y;
        if (prop->phase++ < 64) {
            prop->init.rot.pad = 0;
            prop->init.rot.vx -= 0x20;
        }
    }
}

void SnowBoardFall(SnowProp* prop) {
    if (prop->timer++ > 60 && prop->fade++ > 30) {
        prop->active = 0;
    }
    prop->init.rot.pad = 0;
    prop->init.pos.x += prop->velX;
    prop->velY += 0x1000;
    prop->init.pos.y = prop->velY + prop->init.pos.y;
    prop->init.pos.z += prop->velZ;
    prop->init.rot.vx -= 0x200;
}

void SnowSpawnBoarder(s16 section, SnowRacerSpot* spot) {
    SnowProp* prop;

    if (!g_SnowTimeTrial) {
        SnowPlaceInit(&g_SnowBoarderInit, section, (SnowSpot*)spot);
        prop = SnowSpawnPropAs(section, &g_SnowBoarderInit, SNOW_PROP_KEPT);
        prop->timer = spot->phase;
        prop->init.param[0] = (spot->distance << 12) + prop->init.pos.z;
        prop->fade = -1;
    }
}

void SnowBoarderWait(SnowProp* prop) {
    s32 speed;

    if (prop->init.pos.z - g_SnowRider.position.vz <= 0x200000) {
        prop->fade = 0;
        speed = g_SnowRider.velocityZ;
        prop->init.hitRadius = 0x40;
        prop->init.update = SnowBoarderRace;
        prop->velZ = speed;
    }
}

// Keeps close to the rider until the end of the race.
void SnowBoarderRace(SnowProp* prop) {
    s32 riderZ;
    s32 last;
    s32 speed;
    s32 z;
    s32 lead;

    if (prop->hitFlags) {
        SnowBoarderCrash(prop);
        return;
    }
    riderZ = g_SnowRider.position.vz;
    last = prop->velZ;
    if (riderZ < prop->init.pos.z) {
        z = last - 0x400;
    } else {
        z = last + 0x800;
    }
    if (z < 0x4000) {
        z = 0x4000;
    }
    speed = z;
    prop->velZ = z;
    z = prop->init.pos.z + prop->velZ;
    lead = riderZ - z;
    if (g_SnowRider.speed > 0x200) {
        if (lead > 0x80000) {
            z = riderZ - 0x80000;
            if (speed < g_SnowRider.velocityZ) {
                prop->velZ = g_SnowRider.velocityZ;
            }
        } else if (lead < -0x1000000) {
            z = riderZ + 0x1000000;
        }
    }
    prop->init.pos.z = z;
    prop->init.pos.y = SNOW_SLOPE_Y(z);
    prop->timer += 32;
    prop->init.pos.x += rcos(prop->timer) * 32;
    if (prop->init.param[0] < z) {
        prop->phase = 0;
        prop->init.update = SnowBoarderSlip;
    }
}

void SnowBoarderSlip(SnowProp* prop) {
    s16 spin;

    if (prop->hitFlags) {
        prop->init.hitRadius = 0;
        prop->velX = prop->hitVx * 3 / 4;
        prop->velY = -0x20000;
        prop->velZ = prop->hitVz * 3 / 4;
        prop->init.update = SnowSkierTumble;
        SnowPlaySfx(3, SNOW_SFX_BUMP, 0);
        return;
    }
    prop->timer += 0x10;
    prop->init.pos.x += rcos(prop->timer) * 8;
    prop->init.rot.pad = 0;
    prop->init.pos.z += prop->velZ;
    prop->init.pos.y = SNOW_SLOPE_Y(prop->init.pos.z);
    spin = prop->bounces + 8;
    prop->bounces = spin;
    prop->init.rot.vy = spin + prop->init.rot.vy;
    if (prop->phase++ > 30) {
        prop->velY = -0x20000;
        prop->init.hitRadius = 0;
        prop->init.update = SnowBoarderTumble;
    }
}
