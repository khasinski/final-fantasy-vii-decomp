//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

typedef struct {
    u16 sin;
    u16 cos;
} SnowSinCos;

typedef struct {
    /* 0x00 */ u8 pad00[0x20];
    /* 0x20 */ VECTOR outVel;
    /* 0x30 */ u8 pad30[0x10];
    /* 0x40 */ MATRIX rot;
} SnowSteerWork;

extern u8 g_SnowCourseState;
extern u32 g_SnowButtons;
extern SnowSinCos g_SnowSinCos[4096];

s32 SnowGetSteerMode(SnowRider* rider) {
    if (rider->speed > 1024) {
        if (g_SnowCourseState & 8) {
            return 6;
        }
        if (g_SnowCourse->flags[g_SnowSegment] & 1) {
            return 6;
        }
    }
    if (g_SnowButtons & 0x8000) {
        return 5;
    }
    if (g_SnowButtons & 0x2000) {
        return 4;
    }
    return 3;
}

void SnowSteerRider(SnowRider* rider, s32 steer, SnowSteerWork* work) {
    s32 speedSq;
    s32 sinVal;
    s32 cosVal;
    s32 absSteer;
    s32 drag;
    SnowSinCos* sc;

    if (rider->airborneTicks >= 25) {
        return;
    }

    speedSq = (rider->speed * rider->speed) >> 15;
    steer = (steer * (384 - speedSq)) / 384;
    if (rider->airborneTicks >= 9) {
        steer = (steer * (24 - rider->airborneTicks)) >> 4;
    }

    sc = &g_SnowSinCos[(steer >> 2) & 0xfff];
    sinVal = sc->sin;
    cosVal = sc->cos;

    work->rot.m[0][1] = 0;
    work->rot.m[1][0] = 0;
    work->rot.m[1][1] = 0x1000;
    work->rot.m[1][2] = 0;
    work->rot.m[2][1] = 0;
    work->rot.m[0][2] = sinVal;
    work->rot.m[0][0] = cosVal;
    work->rot.m[2][2] = cosVal;
    work->rot.m[2][0] = -sinVal;

    ApplyMatrixLV(&work->rot, (VECTOR*)&rider->velocityX, &work->outVel);

    absSteer = steer < 0 ? -steer : steer;
    speedSq = (0x4000 - ((speedSq * absSteer) >> 4)) >> 2;
    rider->velocityX = (speedSq * work->outVel.vx) >> 12;
    rider->velocityZ = (speedSq * work->outVel.vz) >> 12;
}
