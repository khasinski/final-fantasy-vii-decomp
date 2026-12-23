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

typedef struct {
    /* 0x00 */ u8 pad00[0x04];
    /* 0x04 */ s16 spinTarget;
    /* 0x06 */ s16 spinRate;
    /* 0x08 */ s16 spinTimer;
    /* 0x0A */ u8 pad0A[0x06];
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 airborneTicks;
    /* 0x14 */ s16 speed;
    /* 0x16 */ u8 pad16[0x1E];
    /* 0x34 */ VECTOR vel;
    /* 0x44 */ u8 pad44[0x22];
    /* 0x66 */ s16 unk66;
    /* 0x68 */ u8 pad68[0x0A];
    /* 0x72 */ s16 unk72;
    /* 0x74 */ s16 pad74;
    /* 0x76 */ s16 spinAngle;
} SnowSpinRider;

extern s16 g_SnowTurnCount;
extern SnowSinCos g_SnowSinCos[4096];

void SnowRunScript(void);
void SnowUpdateSpin(SnowSpinRider* rider, SnowSteerWork* work);

void SnowStateSpinLeft(SnowSpinRider* rider, s32 init, SnowSteerWork* work) {
    s32 steer;
    s32 speedSq;
    s32 sinVal;
    s32 cosVal;
    s32 absSteer;
    SnowSinCos* sc;

    if (init) {
        rider->spinTarget = -128;
        rider->spinRate = 0;
        rider->spinTimer = 64;
        rider->unk66 = 0;
        rider->unk72 = 0;
        g_SnowTurnCount++;
    }

    steer = -rider->unk10;
    if (rider->airborneTicks < 25) {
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

        ApplyMatrixLV(&work->rot, &rider->vel, &work->outVel);

        absSteer = steer < 0 ? -steer : steer;
        speedSq = (0x4000 - ((speedSq * absSteer) >> 4)) >> 2;
        rider->vel.vx = (speedSq * work->outVel.vx) >> 12;
        rider->vel.vz = (speedSq * work->outVel.vz) >> 12;
    }

    SnowUpdateSpin(rider, work);
}

void SnowStateSpinRight(SnowSpinRider* rider, s32 init, SnowSteerWork* work) {
    s32 steer;
    s32 speedSq;
    s32 sinVal;
    s32 cosVal;
    s32 absSteer;
    SnowSinCos* sc;

    if (init) {
        rider->spinTarget = 128;
        rider->spinRate = 0;
        rider->spinTimer = 64;
        rider->unk66 = 0;
        rider->unk72 = 0;
        g_SnowTurnCount++;
    }

    steer = -rider->unk10;
    if (rider->airborneTicks < 25) {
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

        ApplyMatrixLV(&work->rot, &rider->vel, &work->outVel);

        absSteer = steer < 0 ? -steer : steer;
        speedSq = (0x4000 - ((speedSq * absSteer) >> 4)) >> 2;
        rider->vel.vx = (speedSq * work->outVel.vx) >> 12;
        rider->vel.vz = (speedSq * work->outVel.vz) >> 12;
    }

    SnowUpdateSpin(rider, work);
}

void SnowUpdateSpin(SnowSpinRider* rider, SnowSteerWork* work) {
    if (rider->speed < 512) {
        rider->spinTimer = 0;
    }
    if (rider->spinTimer != 0) {
        if (rider->spinTarget != rider->spinRate) {
            rider->spinRate += rider->spinTarget >> 3;
        }
        rider->spinTimer--;
    } else if (rider->spinRate != 0) {
        rider->spinRate -= rider->spinTarget >> 1;
    } else {
        g_SnowTriggerPending[1] = 1;
    }
    rider->spinAngle += rider->spinRate;
    SnowRunScript();
}
