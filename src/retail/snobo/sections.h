#ifndef RETAIL_SNOW_SECTIONS_H
#define RETAIL_SNOW_SECTIONS_H

#include "fall.h"
#include "props.h"
#include "snow.h"
#include <libgpu.h>

// What a section of the course places when the rider reaches it for the first time.

typedef struct {
    SnowPos pos; // of the ground below
    s32 height;
} SnowIciclePos;

typedef struct {
    s16 x, y, z;
} SnowOffset;

// Kinds of icicles and of the balls that roll across the course, which may be added up.
enum { SNOW_ICICLE_LARGE = 1, SNOW_ICICLE_FIXED = 2 }; // a fixed one never drops
enum { SNOW_BALL_FROM_RIGHT = 1, SNOW_BALL_FAST = 2 };

extern SnowPropInit g_SnowBalloon, g_SnowJumper, g_SnowMoogle, g_SnowSign, g_SnowRock, g_SnowSnowman, g_SnowPillar;
extern SnowPropInit g_SnowArch, g_SnowTree, g_SnowSmallTree, g_SnowWalker, g_SnowPatrol, g_SnowRowFlag;
extern s16 g_SnowArchModel;

void SnowPropHitCheck(SnowProp* prop);
void SnowPropJumpBob(SnowProp* prop);
void SnowSpawnIcicle(s16 section, s32 angle, s16 kind, SnowIciclePos* pos);
void SnowSpawnSnowball(s16 section, s32 angle, s16 kind, SnowPos* pos);
void SnowSpawnBoulder(s16 section, s16 path, SnowPos* pos);
void SnowSpawnFlagRow(s32 section);

static inline void SnowSpawnBalloon(s16 section, s32 angle, SnowPos* pos, s32 kind) {
    g_SnowBalloon.param[0] = kind;
    g_SnowBalloon.model = SNOW_MODEL_BALLOON;
    g_SnowBalloon.drawFlags = getClut(0, kind + SNOW_BALLOON_CLUT_Y) + SNOW_BALLOON_SEMI_TRANS;
    g_SnowBalloon.rot.vy = angle;
    g_SnowBalloon.pos.vx = pos->x;
    g_SnowBalloon.pos.vy = pos->y - SNOW_UNITS(160);
    g_SnowBalloon.pos.vz = pos->z;
    SnowSpawnProp(section, &g_SnowBalloon);
}

static inline void SnowSpawnLoose(s16 section, s32 model, s32 angle, SnowPos* pos) {
    g_SnowJumper.model = model;
    g_SnowJumper.rot.vy = angle;
    g_SnowJumper.update = SnowPropHitCheck;
    g_SnowJumper.pos.vx = pos->x;
    g_SnowJumper.pos.vy = g_SnowJumper.pos.pad = pos->y;
    g_SnowJumper.pos.vz = pos->z;
    SnowSpawnProp(section, &g_SnowJumper);
}

static inline void SnowSpawnJumper(s16 section, s32 model, s32 angle, SnowPos* pos) {
    g_SnowJumper.model = model;
    g_SnowJumper.rot.vy = angle;
    g_SnowJumper.update = SnowPropJumpBob;
    g_SnowJumper.pos.vx = pos->x;
    g_SnowJumper.pos.vy = g_SnowJumper.pos.pad = pos->y;
    g_SnowJumper.pos.vz = pos->z;
    SnowSpawnProp(section, &g_SnowJumper);
}

static inline void SnowSpawnMoogle(s16 section, s32 model, s32 angle, SnowPos* pos) {
    g_SnowMoogle.model = model;
    g_SnowMoogle.rot.vy = angle;
    g_SnowMoogle.pos.vx = pos->x;
    g_SnowMoogle.pos.vy = pos->y;
    g_SnowMoogle.pos.vz = pos->z;
    SnowSpawnProp(section, &g_SnowMoogle);
}

static inline void SnowSpawnSign(s16 section, s32 model, s32 angle, SnowPos* pos) {
    g_SnowSign.model = model;
    g_SnowSign.rot.vy = angle;
    g_SnowSign.pos.vx = pos->x;
    g_SnowSign.pos.vy = pos->y;
    g_SnowSign.pos.vz = pos->z;
    SnowSpawnProp(section, &g_SnowSign);
}

static inline void SnowSpawnRock(s16 section, s32 model, s32 angle, SnowPos* pos) {
    g_SnowRock.model = model;
    g_SnowRock.rot.vy = angle;
    g_SnowRock.pos.vx = pos->x;
    g_SnowRock.pos.vy = pos->y;
    g_SnowRock.pos.vz = pos->z;
    SnowSpawnProp(section, &g_SnowRock);
}

static inline void SnowSpawnSnowman(s16 section, s32 angle, SnowPos* pos) {
    g_SnowSnowman.rot.vy = angle;
    g_SnowSnowman.pos.vx = pos->x;
    g_SnowSnowman.pos.vy = pos->y;
    g_SnowSnowman.pos.vz = pos->z;
    SnowSpawnProp(section, &g_SnowSnowman);
}

static inline void SnowSpawnPillar(s16 section, s32 angle, SnowPos* pos) {
    g_SnowPillar.rot.vy = angle;
    g_SnowPillar.pos.vx = pos->x;
    g_SnowPillar.pos.vy = pos->y;
    g_SnowPillar.pos.vz = pos->z;
    SnowSpawnProp(section, &g_SnowPillar);
}

static inline void SnowSpawnArch(s16 section, s32 angle, SnowPos* pos) {
    g_SnowArch.model = g_SnowArchModel;
    g_SnowArch.rot.vy = angle;
    g_SnowArch.pos.vx = pos->x;
    g_SnowArch.pos.vy = pos->y;
    g_SnowArch.pos.vz = pos->z;
    SnowSpawnProp(section, &g_SnowArch);
}

static inline void SnowSpawnTree(s16 section, s32 model, s32 angle, SnowPos* pos) {
    g_SnowTree.model = model;
    g_SnowTree.rot.vy = angle;
    g_SnowTree.pos.vx = pos->x;
    g_SnowTree.pos.vz = pos->z;
    g_SnowTree.pos.vy = pos->y;
    g_SnowTree.pos.pad = pos->y + SNOW_UNITS(1024);
    SnowSpawnProp(section, &g_SnowTree);
}

static inline void SnowSpawnSmallTree(s16 section, s32 model, s32 angle, SnowPos* pos) {
    g_SnowSmallTree.pos.vx = pos->x;
    g_SnowSmallTree.model = model;
    g_SnowSmallTree.rot.vy = angle;
    g_SnowSmallTree.pos.vy = pos->y;
    g_SnowSmallTree.pos.vz = pos->z;
    g_SnowSmallTree.pos.pad = pos->y + SNOW_UNITS(1024);
    SnowSpawnProp(section, &g_SnowSmallTree);
}

// A route holds the start (x, y, z), the X of both turning points, the speed
// (x, z) and which of the two points comes first.
static inline void SnowSpawnWalker(s16 section, s32 angle, s32* route) {
    SnowProp* prop;

    g_SnowWalker.rot.vy = angle;
    g_SnowWalker.pos.vx = route[0];
    g_SnowWalker.pos.vy = route[1];
    g_SnowWalker.pos.pad = route[1] + SNOW_UNITS(1536);
    g_SnowWalker.pos.vz = route[2];
    g_SnowWalker.param[0] = route[3];
    g_SnowWalker.param[1] = route[4];
    prop = SnowSpawnProp(section, &g_SnowWalker);
    prop->velocity.vx = route[5];
    prop->velocity.vz = route[6];
    prop->velocity.pad = route[7];
}

// A route holds the start (x, y, z), the turning point (x, z) and the speed (x, z).
static inline void SnowSpawnPatrol(s16 section, s32 angle, s32* route) {
    SnowProp* prop;

    g_SnowPatrol.rot.vy = angle;
    g_SnowPatrol.pos.vx = route[0];
    g_SnowPatrol.pos.vy = route[1];
    g_SnowPatrol.pos.pad = route[1] + SNOW_UNITS(1536);
    g_SnowPatrol.pos.vz = route[2];
    g_SnowPatrol.param[0] = route[3];
    g_SnowPatrol.param[1] = route[4];
    prop = SnowSpawnProp(section, &g_SnowPatrol);
    prop->velocity.vx = route[5];
    prop->velocity.vz = route[6];
}

#endif
