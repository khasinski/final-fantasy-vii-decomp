//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"
#include "sections.h"

extern SnowPropInit g_SnowThrown;
extern SnowPropInit g_SnowIcicle;
extern SnowPropInit g_SnowBall;
extern s16 g_SnowBallSfxFrame; // when the last thump was played, and how loud
extern s16 g_SnowBallSfxVolume;
extern SnowPropInit g_SnowBoulder;
extern s16 g_SnowBallSpeed[];
extern s16 g_SnowBoulderAngle[];
extern SnowPos g_SnowBoulderSpeed[];
extern s16 g_SnowFrameCount;

s32 rand(void);
void SnowPropIcicleWait(SnowProp* prop);
void SnowPropBallWait(SnowProp* prop);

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
        SnoboPlayChannelSfx(2, 0xF0, 0);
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
            if (volume >= g_SnowBallSfxVolume || g_SnowFrameCount - g_SnowBallSfxFrame > 10) {
                g_SnowBallSfxVolume = volume;
                g_SnowBallSfxFrame = g_SnowFrameCount;
                SnoboPlayChannelSfx(4, 0x1AB, volume);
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
