//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"

#include <libgte.h>

// A big snowball swings across the course with a runner on top of it.
enum { ROLLER_RUNNER, ROLLER_TURN_SHIFT, ROLLER_SPEED_SHIFT };

extern SnowPropInit g_SnowRollerInit;
extern SnowPropInit g_SnowRunnerInit;
extern s16 g_SnowRunFrames[6];
extern s16 g_Snow2TriggerId;

void SnowRollerThrown(SnowProp* prop);

void SnowSpawnRoller(s16 section, SnowRollerSpot* spot) {
    SnowProp* ball;
    SnowProp* runner;

    if (!g_Snow2FinishFlag) {
        if (spot->large) {
            g_SnowRollerInit.model = 0xE8;
            g_SnowRollerInit.hitRadius = 0xA0;
            g_SnowRollerInit.hitAbove = 0x100;
            g_SnowRollerInit.hitBelow = 0xE0;
        } else {
            g_SnowRollerInit.model = 0xE9;
            g_SnowRollerInit.hitRadius = 0x60;
            g_SnowRollerInit.hitAbove = 0xC0;
            g_SnowRollerInit.hitBelow = 0xA0;
        }
        SnowPlaceInit(&g_SnowRollerInit, section, (SnowSpot*)spot);
        ball = SnowSpawnPropAs(section, &g_SnowRollerInit, SNOW_PROP_ACTIVE);
        ball->init.pos.y += spot->large ? -0x80000 : -0x40000;
        g_SnowRunnerInit.pos.y = ball->init.pos.y + (spot->large ? -0x80000 : -0x40000);
        g_SnowRunnerInit.rot.vy = spot->angle;
        runner = SnowSpawnPropAs(section, &g_SnowRunnerInit, SNOW_PROP_ACTIVE);
        ball->init.param[ROLLER_RUNNER] = (s32)runner;
        ball->init.param[ROLLER_TURN_SHIFT] = spot->turnShift;
        ball->init.param[ROLLER_SPEED_SHIFT] = spot->speedShift;
        ball->phase = spot->phase;
    }
}

inline s16 SnowRunFrame(s32 step) {
    return g_SnowRunFrames[step % 6];
}

// Turns the vector of the work area around Y. The result goes to the
// translation of the matrix.
static inline void SnowTurnVector(s16 angle, SnowPropWork* work) {
    SnowSinCos* entry;
    MATRIX* mat;
    s16 sin;
    s16 cos;

    mat = &work->mat;
    entry = &g_SnoboSinCosTable[angle & 0xFFF];
    sin = entry->sin;
    cos = entry->cos;
    mat->m[0][1] = 0;
    mat->m[0][2] = sin;
    mat->m[1][0] = 0;
    mat->m[1][1] = 0x1000;
    mat->m[1][2] = 0;
    mat->m[2][0] = -sin;
    mat->m[2][1] = 0;
    mat->m[0][0] = cos;
    mat->m[2][2] = cos;
    ApplyMatrix(mat, &work->vector, (VECTOR*)mat->t);
}

void SnowRoller(SnowProp* prop, SnowPropWork* work) {
    SnowProp* runner;
    s32 shift;

    runner = SNOW_PART(prop, ROLLER_RUNNER);
    if (prop->timer) {
        if (prop->phase++ > 60) {
            prop->fade++;
            runner->fade++;
            if (prop->fade > 30) {
                prop->active = 0;
                runner->active = 0;
                return;
            }
        }
    } else if (prop->hitFlags) {
        g_Snow2TriggerId = prop->section;
        if (prop->hitFlags & 2) {
            // The ball goes to one side and the runner to the other.
            prop->init.hitRadius = 0;
            work->vector.vx = prop->hitVx >> 12;
            work->vector.vz = prop->hitVz >> 12;
            SnowTurnVector(0x100, work);
            prop->velX = work->mat.t[0] << 12;
            prop->velY = -0x28000;
            prop->velZ = work->mat.t[2] << 12;
            prop->init.update = SnowRollerThrown;
            SnowTurnVector(-0x100, work);
            runner->velX = work->mat.t[0] << 12;
            runner->velY = -0x28000;
            runner->velZ = work->mat.t[2] << 12;
            runner->init.model = 0xCA;
            runner->init.update = SnowRollerThrown;
            runner->init.subModel = 0xD0;
            SnoboPlayChannelSfx(3, 0x135, 0);
        } else {
            prop->timer = 1;
        }
    }

    work->vector.vx = 0;
    work->vector.vy = 0;
    shift = prop->init.param[ROLLER_TURN_SHIFT];
    work->vector.vz = rcos(prop->phase++ << shift);
    prop->init.rot.vz = rsin(prop->phase << shift);
    prop->init.rot.pad = 0;
    SnowYawMatrix(prop->init.rot.vy + 0x400, &work->mat);
    ApplyMatrixSV(&work->mat, &work->vector, &work->vector);
    shift = prop->init.param[ROLLER_SPEED_SHIFT];
    runner->init.pos.x = prop->init.pos.x += work->vector.vx << shift;
    runner->init.pos.z = prop->init.pos.z += work->vector.vz << shift;
    runner->init.subModel = SnowRunFrame(runner->phase++ >> 2);
}

void SnowRollerThrown(SnowProp* prop) {
    if (prop->timer++ > 60) {
        if (prop->fade++ > 30) {
            prop->active = 0;
            return;
        }
    }
    prop->section = g_Snow2CurSection;
    prop->init.pos.x += prop->velX;
    prop->velY += 0x1000;
    prop->init.pos.y = prop->velY + prop->init.pos.y;
    prop->init.pos.z += prop->velZ;
    prop->init.rot.pad = 0;
    prop->init.rot.vx += 0x80;
}
