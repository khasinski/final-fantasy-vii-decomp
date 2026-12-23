//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"
#include "yaw.h"

typedef struct {
    /* 0x00 */ u8 pad00[0x20];
    /* 0x20 */ VECTOR thrust;
    /* 0x30 */ u8 pad30[0x10];
    /* 0x40 */ MATRIX yaw;
} SnowPushWork;

#define SNOW_PAD_UP 0x1000
#define SNOW_PAD_RIGHT 0x2000
#define SNOW_PAD_LEFT 0x8000

extern u32 g_SnowButtons;
#ifdef SNOW_SECOND_COURSE
extern s16 g_SnowTurnCount;
#define g_SnowTumbleCount g_SnowTurnCount
#define SNOW_TUMBLE_SPEED(speed) ((speed) / 3)
#else
extern s16 g_SnowCrashCount;
#define g_SnowTumbleCount g_SnowCrashCount
#define SNOW_TUMBLE_SPEED(speed) ((speed) >> 1)
#endif
extern u8 g_SnowBranch;
extern u8 g_SnowScriptFlag;

void SnowRunScript(void);
void SnowAlignYawToVel(SnowRider* rider);
s32 rand(void);

void SnowStateLand(SnowRider* rider) {
    rider->tilt.vy = 0;
    SnowRunScript();
    SnowAlignYawToVel(rider);
}

void SnowStateRecover(SnowRider* rider) {
    rider->tilt.vy = 0;
    SnowRunScript();
    SnowAlignYawToVel(rider);
}

// The rider slides to one side after hitting something.
void SnowStateTumble(SnowRider* rider, s32 init, SnowPushWork* work) {
    s32 turn;
    s32 drift;

    if (init) {
        rider->drift = rider->state.bytes[0] == 8 ? -24 : 24;
        rider->tilt.vy = 0;
        rider->normal.pad = 0;
        rider->velocityX = SNOW_TUMBLE_SPEED(rider->velocityX);
        rider->velocityZ = SNOW_TUMBLE_SPEED(rider->velocityZ);
        g_SnowTumbleCount++;
    }
    if (g_SnowButtons & SNOW_PAD_LEFT) {
        turn = -((rand() & 0xF) + 4);
    } else if (g_SnowButtons & SNOW_PAD_RIGHT) {
        turn = (rand() & 0xF) + 4;
    } else {
        turn = 0;
    }
    SnowYawMatrix(turn + rider->drift, &work->yaw);
    ApplyMatrixLV(&work->yaw, (VECTOR*)&rider->velocityX, (VECTOR*)&rider->velocityX);
    drift = rider->drift;
    if (drift != 0) {
        if (drift > 0) {
            drift -= 2;
        } else {
            drift += 2;
        }
        rider->drift = drift;
    }
    SnowRunScript();
    SnowAlignYawToVel(rider);
}

// The rider pushes off with the hands while the button is held.
void SnowStatePush(SnowRider* rider, s32 init, SnowPushWork* work) {
    s16 turn;
    s16 step;

    if (init) {
        rider->normal.pad = 1;
    }
    if (g_SnowScriptFlag) {
        work->thrust.vx = 0;
        work->thrust.vy = 0;
        work->thrust.vz = -0x3000;
        SnowYawMatrix(rider->heading, &work->yaw);
        ApplyMatrixLV(&work->yaw, &work->thrust, &work->thrust);
        rider->velocityX += work->thrust.vx;
        rider->velocityZ += work->thrust.vz;
#ifndef RETAIL_JP
        g_SnowScriptFlag--;
#endif
    }
    step = 32 - (rider->speed >> 4);
    if (g_SnowButtons & SNOW_PAD_LEFT) {
        turn = -step;
    } else {
        turn = g_SnowButtons & SNOW_PAD_RIGHT ? step : 0;
    }
    if (turn != 0) {
        rider->heading += turn;
        SnowYawMatrix(turn, &work->yaw);
        ApplyMatrixLV(&work->yaw, (VECTOR*)&rider->velocityX, (VECTOR*)&rider->velocityX);
    }
    g_SnowBranch = rider->speed >= 256 || !(g_SnowButtons & SNOW_PAD_UP);
    SnowRunScript();
    if (rider->state.bytes[0] != 2) {
        rider->normal.pad = 0;
    }
}
