//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"
#include "sections.h"
#include "tmd.h"

s32 rand(void);
void SnowPropIcicleDrop(SnowProp* prop);
void SnowPropBoulderWait(SnowProp* prop);
void SnowPropBoulderRoll(SnowProp* prop);
void SnowPropIcicleWait(SnowProp* prop);
void SnowPropBallWait(SnowProp* prop);
void SnowPropBounce(SnowProp* prop);

SnowPropInit g_SnowThrown = SNOW_PROP(0x105, 0x10B, 0, SNOW_DRAW_G3, 0, 0, 0, SNOW_HITS(0, 0, 0, 0), SnowPropBounce);
SnowPropInit g_SnowIcicle =
    SNOW_PROP(0, 0, 0, SNOW_DRAW_G3, 0, 0, 0,
              SNOW_HITS(0, 0, SNOW_STATE_CRASH_BACK, SNOW_STATE_CRASH_BACK), SnowPropIcicleWait);
s16 g_SnowBallSfxFrame = 0; // when the last thump was played, and how loud
s16 g_SnowBallSfxVolume = 0;
SnowPropInit g_SnowBall = SNOW_PROP(0x10E, 0, 0, SNOW_DRAW_G3, 0, 0x80, 0x80,
                                    SNOW_HITS(0, 0, SNOW_HIT_FALL, SNOW_STATE_CRASH), SnowPropBallWait);
s16 g_SnowBallSpeed[4] = {-16, 16, -20, 20};
SnowPropInit g_SnowBoulder =
    SNOW_PROP(0x10E, 0, 0, SNOW_DRAW_G3, 0, 0x80, 0x80,
              SNOW_HITS(SNOW_STATE_CRASH_BACK, SNOW_STATE_CRASH_BACK, SNOW_HIT_FALL, SNOW_STATE_CRASH),
              SnowPropBoulderWait);
// The four paths of the boulders.
SnowPos g_SnowBoulderSpeed[4] = {
    {-70848, 8096, 20672},
    {8320, 8096, -73536},
    {-85584, 12557, -4850},
    {-19509, 12611, -83833},
};
s16 g_SnowBoulderAngle[4] = {0x478, -8, 0x378, 0xF8};
u16 g_SnowBoulderDelays[2] = {128, 152};
u16 g_SnowBoulderSpin[4] = {0x48, 0x48, 0x60, 0x60};

void SnowSpawnThrown(s16 section, s32 angle, SnowPos* pos, SnowPos* velocity) {
    SnowProp* prop;

    g_SnowThrown.rot.vy = angle;
    g_SnowThrown.pos.x = pos->x;
    g_SnowThrown.pos.y = pos->y;
    g_SnowThrown.pos.z = pos->z;
    prop = SnowSpawnProp(section, &g_SnowThrown);
    prop->velX = velocity->x;
    prop->velY = velocity->y - 0x1000;
    prop->velZ = velocity->z;
}

void SnowSpawnIcicle(s16 section, s32 angle, s16 kind, SnowIciclePos* pos) {
    if (kind & 2) {
        g_SnowIcicle.update = NULL;
        g_SnowIcicle.hitRadius = 0;
    } else {
        g_SnowIcicle.update = SnowPropIcicleWait;
    }
    g_SnowIcicle.model = (kind & 1) + 0x10C;
    g_SnowIcicle.rot.vy = angle;
    g_SnowIcicle.pos.x = pos->pos.x;
    g_SnowIcicle.pos.y = pos->pos.y - pos->height;
    g_SnowIcicle.ground = pos->pos.y + 0x20000;
    g_SnowIcicle.pos.z = pos->pos.z;
    g_SnowIcicle.param[0] = kind;
    SnowSpawnProp(section, &g_SnowIcicle);
}

void SnowPropBallBounce(SnowProp* prop) {
    s16 left;
    s16 volume;

    left = prop->timer--;
    if (left == 0) {
        if (prop->phase) {
            prop->active = 0;
        } else {
            prop->init.hitRadius = 0;
            prop->timer = (rand() & 0x1F) + 8;
            prop->init.update = SnowPropBallWait;
            prop->fade = -1;
        }
        return;
    }
    if (left < 16) {
        prop->fade++;
    }
    if (prop->hitFlags) {
        prop->hitFlags = 0;
        prop->init.hitRadius = 0;
        prop->phase = 1;
        SnowPlaySfx(2, SNOW_SFX_PROP_HIT, 0);
    }
    prop->init.rot.pad = 0;
    prop->init.pos.x += prop->velX;
    prop->init.pos.z += prop->velZ;
    prop->init.pos.y += prop->velY;
    prop->velY += 0x1000;
    prop->init.rot.vz += -prop->velX >> 11;
    if (prop->init.pos.y > prop->init.ground) {
        prop->init.pos.y = prop->init.ground;
        prop->velY = -prop->velY >> 1;
        if (prop->bounces++ < 3) {
            volume = (7 - (prop->section - g_SnowCurSec)) << 4;
            if (volume >= g_SnowBallSfxVolume || (s16)g_SnowFrameCounter - g_SnowBallSfxFrame > 10) {
                g_SnowBallSfxVolume = volume;
                g_SnowBallSfxFrame = g_SnowFrameCounter;
                SnowPlaySfx(4, SNOW_SFX_THUD, volume);
            }
        }
    }
}

// Snowballs roll across the course from its left (odd kinds) or right side.
void SnowSpawnSnowball(s16 section, s32 angle, s16 kind, SnowPos* pos) {
    SnowProp* prop;
    s32 delta;

    delta = kind & 1 ? -0xC0000 : 0xC0000;
    g_SnowBall.rot.vy = angle;
    g_SnowBall.param[0] = delta + pos->x;
    g_SnowBall.param[1] = pos->y - 0x400000;
    g_SnowBall.param[2] = delta + pos->z;
    g_SnowBall.ground = pos->y - 0x80000;
    g_SnowBall.param[3] = kind & 2 ? 0x68 : 0x90;
    prop = SnowSpawnProp(section, &g_SnowBall);
    delta = g_SnowBallSpeed[kind] << 12;
    prop->velX = delta;
    prop->velZ = delta;
    prop->fade = -1;
}

void SnowSpawnBoulder(s16 section, s16 path, SnowPos* pos) {
    SnowProp* prop;

    g_SnowBoulder.rot.vy = g_SnowBoulderAngle[path];
    g_SnowBoulder.param[0] = pos->x;
    g_SnowBoulder.param[1] = pos->y - 0x80000;
    g_SnowBoulder.param[2] = pos->z;
    g_SnowBoulder.param[3] = path;
    prop = SnowSpawnProp(section, &g_SnowBoulder);
    prop->velX = g_SnowBoulderSpeed[path].x;
    prop->velY = g_SnowBoulderSpeed[path].y;
    prop->velZ = g_SnowBoulderSpeed[path].z;
    prop->fade = -1;
}

void SnowPropIcicleDrop(SnowProp* prop) {
    if (prop->timer++ < 8) {
        prop->init.drawMode = SNOW_DRAW_G3_FOG;
        prop->init.drawFlags = (8 - prop->timer) << 7;
    } else {
        prop->init.drawMode = SNOW_DRAW_G3;
    }

    prop->velY += 0x1000;
    prop->init.pos.y += prop->velY;
    if (prop->init.pos.y > prop->init.ground) {
        prop->init.update = SnowPropFadeOut;
        prop->timer = 0x3C;
    }

    if (prop->phase == 0 && prop->init.pos.y > prop->init.ground - 0x20000) {
        SnowPlaySfx(3, SNOW_SFX_THUD, 0);
        prop->phase = 1;
    }

    if (prop->hitFlags & SNOW_HIT_FAST) {
        SnowPlaySfx(2, SNOW_SFX_PROP_HIT, 0);
        prop->hitFlags = 0;
        prop->init.hitRadius = 0;
    }
}

void SnowPropBoulderWait(SnowProp* prop) {
    if (prop->section - g_SnowCurSec < 4) {
        if (--prop->timer != -1) {
            prop->fade = -1;
            return;
        }
        prop->init.hitRadius = 0xA0;
        prop->init.pos.x = prop->init.param[0];
        prop->init.pos.y = prop->init.param[1];
        prop->init.pos.z = prop->init.param[2];
        prop->timer = g_SnowBoulderDelays[prop->init.param[3] >> 1];
        prop->fade = 0;
        prop->init.update = SnowPropBoulderRoll;
    }
}

void SnowPropBoulderRoll(SnowProp* prop) {
    s16 t;

    if (prop->hitFlags) {
        prop->hitFlags = 0;
        prop->init.hitRadius = 0;
        prop->phase = 1;
        SnowPlaySfx(2, SNOW_SFX_PROP_HIT, 0);
    }
    t = prop->timer--;
    if (t == 0) {
        if (prop->phase) {
            prop->active = 0;
        } else {
            prop->hitFlags = 0;
            prop->init.update = SnowPropBoulderWait;
            prop->timer = (rand() & 0x1F) + 8;
        }
    } else if (t < 0x10) {
        prop->fade++;
    }
    prop->init.pos.x += prop->velX;
    prop->init.pos.y += prop->velY;
    prop->init.pos.z += prop->velZ;
    prop->init.rot.vx += g_SnowBoulderSpin[prop->init.param[3]];
    prop->init.rot.pad = 0;
}

// The icicle drops when the rider comes close.
void SnowPropIcicleWait(SnowProp* prop) {
    s32 dx;
    s32 dz;

    prop->fade = -(prop->section - g_SnowCurSec >= 3);
    dx = (g_SnowRider.position.vx - prop->init.pos.x) >> 12;
    dz = (g_SnowRider.position.vz - prop->init.pos.z) >> 12;
    if (SquareRoot0(dx * dx + dz * dz) < g_SnowRider.speed + 0x400) {
        prop->init.update = SnowPropIcicleDrop;
        if (prop->init.param[0] & 1) {
            prop->init.hitRadius = 0x60;
        } else {
            prop->init.hitRadius = 0x40;
        }
        prop->init.hitAbove = 0x100;
        prop->init.hitBelow = 0x100;
    }
}

void SnowPropBallWait(SnowProp* prop) {
    if (prop->section - g_SnowCurSec < 4) {
        if (--prop->timer != -1) {
            prop->fade = -1;
            return;
        }
        prop->init.hitRadius = 0xA0;
        prop->fade = 0;
        prop->velY = 0x8000;
        prop->bounces = 0;
        prop->timer = prop->init.param[3];
        prop->init.pos.x = prop->init.param[0];
        prop->init.pos.y = ((rand() & 0xF) << 16) + prop->init.param[1];
        prop->init.pos.z = prop->init.param[2];
        prop->init.update = SnowPropBallBounce;
    }
}
