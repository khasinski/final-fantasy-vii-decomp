#ifndef RETAIL_SNOW_SECTIONS_H
#define RETAIL_SNOW_SECTIONS_H

#include "props.h"
#include "snow.h"

// What a section of the course places when the rider reaches it for the first time.

typedef struct {
    SnowPos pos; // of the ground below
    s32 height;
} SnowIciclePos;

typedef struct {
    s16 x, y, z;
} SnowOffset;

extern SnowPropInit g_SnowBalloon, g_SnowJumper, g_SnowMoogle, g_SnowSign, g_SnowRock, g_SnowSnowman, g_SnowPillar;
extern SnowPropInit g_SnowArch, g_SnowTree, g_SnowSmallTree, g_SnowWalker, g_SnowPatrol, g_SnowRowFlag;
extern s16 g_SnowArchModel;
extern SnowPos g_SnowSectionOrigins[]; // whole world units
extern s16 g_SnowCurSec;
extern u16 g_SnowGoalTimer;
extern s16 g_SnowTotalScore;

void SnowStartJumpSfx(void);
void SnoboPlayChannelSfx(s32 channel, s32 sound, s32 pan);
void SnowPropHitCheck(SnowProp* prop);
void SnowPropJumpBob(SnowProp* prop);
void SnowSpawnIcicle(s16 section, s32 angle, s16 kind, SnowIciclePos* pos);
void SnowSpawnSnowball(s16 section, s32 angle, s16 kind, SnowPos* pos);
void SnowSpawnBoulder(s16 section, s16 path, SnowPos* pos);
void SnowSpawnFlagRow(s32 section);

static inline void SnowSpawnBalloon(s16 section, s32 angle, SnowPos* pos, s32 kind) {
    g_SnowBalloon.param[0] = kind;
    g_SnowBalloon.model = 0xF0;
    g_SnowBalloon.drawFlags = 0x2007C00 + kind * 0x40;
    g_SnowBalloon.rot.vy = angle;
    g_SnowBalloon.pos.x = pos->x;
    g_SnowBalloon.pos.y = pos->y - 0xA0000;
    g_SnowBalloon.pos.z = pos->z;
    SnowSpawnProp(section, &g_SnowBalloon);
}

static inline void SnowSpawnHopper(s16 section, s32 model, s32 angle, SnowPos* pos) {
    g_SnowJumper.model = model;
    g_SnowJumper.rot.vy = angle;
    g_SnowJumper.update = SnowPropHitCheck;
    g_SnowJumper.pos.x = pos->x;
    g_SnowJumper.pos.y = g_SnowJumper.ground = pos->y;
    g_SnowJumper.pos.z = pos->z;
    SnowSpawnProp(section, &g_SnowJumper);
}

static inline void SnowSpawnJumper(s16 section, s32 model, s32 angle, SnowPos* pos) {
    g_SnowJumper.model = model;
    g_SnowJumper.rot.vy = angle;
    g_SnowJumper.update = SnowPropJumpBob;
    g_SnowJumper.pos.x = pos->x;
    g_SnowJumper.pos.y = g_SnowJumper.ground = pos->y;
    g_SnowJumper.pos.z = pos->z;
    SnowSpawnProp(section, &g_SnowJumper);
}

static inline void SnowSpawnMoogle(s16 section, s32 model, s32 angle, SnowPos* pos) {
    g_SnowMoogle.model = model;
    g_SnowMoogle.rot.vy = angle;
    g_SnowMoogle.pos.x = pos->x;
    g_SnowMoogle.pos.y = pos->y;
    g_SnowMoogle.pos.z = pos->z;
    SnowSpawnProp(section, &g_SnowMoogle);
}

static inline void SnowSpawnSign(s16 section, s32 model, s32 angle, SnowPos* pos) {
    g_SnowSign.model = model;
    g_SnowSign.rot.vy = angle;
    g_SnowSign.pos.x = pos->x;
    g_SnowSign.pos.y = pos->y;
    g_SnowSign.pos.z = pos->z;
    SnowSpawnProp(section, &g_SnowSign);
}

static inline void SnowSpawnRock(s16 section, s32 model, s32 angle, SnowPos* pos) {
    g_SnowRock.model = model;
    g_SnowRock.rot.vy = angle;
    g_SnowRock.pos.x = pos->x;
    g_SnowRock.pos.y = pos->y;
    g_SnowRock.pos.z = pos->z;
    SnowSpawnProp(section, &g_SnowRock);
}

static inline void SnowSpawnSnowman(s16 section, s32 angle, SnowPos* pos) {
    g_SnowSnowman.rot.vy = angle;
    g_SnowSnowman.pos.x = pos->x;
    g_SnowSnowman.pos.y = pos->y;
    g_SnowSnowman.pos.z = pos->z;
    SnowSpawnProp(section, &g_SnowSnowman);
}

static inline void SnowSpawnPillar(s16 section, s32 angle, SnowPos* pos) {
    g_SnowPillar.rot.vy = angle;
    g_SnowPillar.pos.x = pos->x;
    g_SnowPillar.pos.y = pos->y;
    g_SnowPillar.pos.z = pos->z;
    SnowSpawnProp(section, &g_SnowPillar);
}

static inline void SnowSpawnArch(s16 section, s32 angle, SnowPos* pos) {
    g_SnowArch.model = g_SnowArchModel;
    g_SnowArch.rot.vy = angle;
    g_SnowArch.pos.x = pos->x;
    g_SnowArch.pos.y = pos->y;
    g_SnowArch.pos.z = pos->z;
    SnowSpawnProp(section, &g_SnowArch);
}

static inline void SnowSpawnTree(s16 section, s32 model, s32 angle, SnowPos* pos) {
    g_SnowTree.model = model;
    g_SnowTree.rot.vy = angle;
    g_SnowTree.pos.x = pos->x;
    g_SnowTree.pos.z = pos->z;
    g_SnowTree.pos.y = pos->y;
    g_SnowTree.ground = pos->y + 0x400000;
    SnowSpawnProp(section, &g_SnowTree);
}

static inline void SnowSpawnSmallTree(s16 section, s32 model, s32 angle, SnowPos* pos) {
    g_SnowSmallTree.pos.x = pos->x;
    g_SnowSmallTree.model = model;
    g_SnowSmallTree.rot.vy = angle;
    g_SnowSmallTree.pos.y = pos->y;
    g_SnowSmallTree.pos.z = pos->z;
    g_SnowSmallTree.ground = pos->y + 0x400000;
    SnowSpawnProp(section, &g_SnowSmallTree);
}

// A route holds the start (x, y, z), the turning point (x, z), the speed (x, z)
// and, for walkers, the direction of the first leg.
static inline void SnowSpawnWalker(s16 section, s32 angle, s32* route) {
    SnowProp* prop;

    g_SnowWalker.rot.vy = angle;
    g_SnowWalker.pos.x = route[0];
    g_SnowWalker.pos.y = route[1];
    g_SnowWalker.ground = route[1] + 0x600000;
    g_SnowWalker.pos.z = route[2];
    g_SnowWalker.param[0] = route[3];
    g_SnowWalker.param[1] = route[4];
    prop = SnowSpawnProp(section, &g_SnowWalker);
    prop->velX = route[5];
    prop->velZ = route[6];
    prop->accel = route[7];
}

static inline void SnowSpawnPatrol(s16 section, s32 angle, s32* route) {
    SnowProp* prop;

    g_SnowPatrol.rot.vy = angle;
    g_SnowPatrol.pos.x = route[0];
    g_SnowPatrol.pos.y = route[1];
    g_SnowPatrol.ground = route[1] + 0x600000;
    g_SnowPatrol.pos.z = route[2];
    g_SnowPatrol.param[0] = route[3];
    g_SnowPatrol.param[1] = route[4];
    prop = SnowSpawnProp(section, &g_SnowPatrol);
    prop->velX = route[5];
    prop->velZ = route[6];
}

// Falling behind a cliff makes the rider scream.
static inline void SnowCheckFall(s32 section) {
    if (g_SnowCurSec == section && g_SnowRider.state.bytes[0] != 11 &&
        (g_SnowRider.ground - g_SnowRider.position.vy) >> 12 > 0x240) {
        SnowStartJumpSfx();
    }
}

#endif
