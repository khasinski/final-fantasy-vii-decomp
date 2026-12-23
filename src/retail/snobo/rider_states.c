//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "rider.h"

void SnowPlaySfx(s32 channel, s32 sound, s32 volume);

#define SNOW_MAX_LEAN 0x20
#define SNOW_SHARP_LEAN 0x80

#ifdef SNOW_VARIABLE_POSE
#define SNOW_POSE_COMPONENTS g_SnowScriptData->poseComponents
#define SNOW_POSE_WORDS g_SnowScriptData->poseWords
#define SNOW_POSE_UPRIGHT g_SnowScriptData->upright.pose
#define SNOW_POSE_LEAN_LEFT g_SnowScriptData->leanLeft.pose
#define SNOW_OFFSET_LEAN_LEFT g_SnowScriptData->leanLeft.offset
#define SNOW_POSE_LEAN_RIGHT g_SnowScriptData->leanRight.pose
#define SNOW_OFFSET_LEAN_RIGHT g_SnowScriptData->leanRight.offset
#define SNOW_POSE_RISE g_SnowScriptData->rise.pose
#define SNOW_OFFSET_RISE g_SnowScriptData->rise.offset
#define SNOW_POSE_CROUCH g_SnowScriptData->crouch.pose
#define SNOW_OFFSET_CROUCH g_SnowScriptData->crouch.offset
#else
#ifdef RETAIL_JP
#define SNOW_RISE 22
#define SNOW_LEAN_RIGHT 23
#define SNOW_LEAN_LEFT 30
#define SNOW_UPRIGHT 97
#define SNOW_CROUCH 187
#else
#define SNOW_RISE 19
#define SNOW_LEAN_RIGHT 20
#define SNOW_LEAN_LEFT 21
#define SNOW_UPRIGHT 65
#define SNOW_CROUCH 105
#endif
#define SNOW_POSE_COMPONENTS 57
#define SNOW_POSE_WORDS LEN(g_SnowPoses[0])
#define SNOW_POSE_UPRIGHT g_SnowPoses[SNOW_UPRIGHT]
#define SNOW_POSE_LEAN_LEFT g_SnowPoses[SNOW_LEAN_LEFT]
#define SNOW_OFFSET_LEAN_LEFT g_SnowOffsets[SNOW_LEAN_LEFT]
#define SNOW_POSE_LEAN_RIGHT g_SnowPoses[SNOW_LEAN_RIGHT]
#define SNOW_OFFSET_LEAN_RIGHT g_SnowOffsets[SNOW_LEAN_RIGHT]
#define SNOW_POSE_RISE g_SnowPoses[SNOW_RISE]
#define SNOW_OFFSET_RISE g_SnowOffsets[SNOW_RISE]
#define SNOW_POSE_CROUCH g_SnowPoses[SNOW_CROUCH]
#define SNOW_OFFSET_CROUCH g_SnowOffsets[SNOW_CROUCH]
extern s32 g_SnowPoses[][29];
extern s16 g_SnowOffsets[][3];
#endif

#ifdef SNOW_SECOND_COURSE
#define SNOW_TUMBLE_SPEED(speed) ((speed) / 3)
#else
#define SNOW_TUMBLE_SPEED(speed) ((speed) >> 1)
#endif

typedef struct {
    s16 value;
} SnowYaw;

extern u16 g_SnowFrameCounter;
extern u8 g_SnowCrashVariant; // how the rider lies after a crash
#ifdef SNOW_SECOND_COURSE
extern SnowYaw g_SnowSegYaw;
#endif

s32 SnowAboveThreshold(SnowRider* rider);
s32 SnowGetSteerMode(SnowRider* rider);
void SnowSteerRider(SnowRider* rider, s32 steer, SnowRiderWork* work);
void SnowUpdateSpin(SnowRider* rider, SnowRiderWork* work);
void SnowApplyBrake(SnowRider* rider);
void SnowBlendPose(void* from, void* to, void* offsetFrom, void* offsetTo, s32 weight);
s16 SnowStepAngle(s32 target, s32 current, s32 step);
s32 rand(void);

// Plays the script of the rider, who stands up first.
void SnowStateScript(SnowRider* rider, s32 init) {
    if (init) {
        g_SnowRider.fall[2] = 0;
        g_SnowRider.fall[1] = 0;
        g_SnowRider.fall[0] = 0;
    }
    SnowRunScript();
}

void SnowStateIdle(SnowRider* rider) {
#ifdef SNOW_SECOND_COURSE
    rider->tilt.vy = 0;
    rider->normal.pad = 0;
#else
    rider->normal.pad = 0;
    rider->tilt.vy = 0;
#endif
    g_SnowBranch = rider->speed < 256;
    SnowRunScript();

    if ((g_SnowPressedButtons & SNOW_PAD_JUMP) && rider->airborneTicks < 8) {
        rider->state.value = SnowGetSteerMode(rider);
    } else if (g_SnowButtons & SNOW_PAD_LEFT) {
        if (rider->speed > 32) {
            rider->state.value = SNOW_STATE_TURN_LEFT;
        } else {
            rider->heading -= 32;
        }
    } else if (g_SnowButtons & SNOW_PAD_RIGHT) {
        if (rider->speed > 32) {
            rider->state.value = SNOW_STATE_TURN_RIGHT;
        } else {
            rider->heading += 32;
        }
    } else if ((g_SnowButtons & SNOW_PAD_BRAKE) && rider->speed > 256) {
        rider->state.value = SNOW_STATE_CROUCH;
    } else if (rider->speed < 256 && (g_SnowButtons & SNOW_PAD_UP)) {
        rider->state.value = SNOW_STATE_PUSH;
    }

    SnowAlignYawToVel(rider);
}

void SnowStateTurnLeft(SnowRider* rider, s32 init, SnowRiderWork* work) {
    s32* dst;
    s32* src;
    s32 i;
    s32 lean;
    s32 step;

    if (init) {
#ifndef SNOW_SECOND_COURSE
        rider->normal.pad = 0;
#endif
        rider->lean = 0;
        rider->carve = 0;
#ifdef SNOW_SECOND_COURSE
        rider->normal.pad = 0;
#endif
        dst = g_SnowPoseFrom;
        src = SNOW_POSE_UPRIGHT;
        for (i = SNOW_POSE_WORDS; --i != -1;) {
            *dst++ = *src++;
        }
        g_SnowOffsetFrom = g_SnowOffset;
    }
    if (g_SnowButtons & SNOW_PAD_LEFT) {
        lean = g_SnowButtons & SNOW_PAD_SHARP ? SNOW_SHARP_LEAN : SNOW_MAX_LEAN;
    } else {
        lean = 0;
    }
    step = 1;
    if (g_SnowButtons & SNOW_PAD_SHARP) {
        step = 2;
    }
    if (lean == 0) {
        step *= 2;
    }
    if (rider->lean < lean) {
        rider->lean += step;
        if (rider->lean > lean) {
            rider->lean = lean;
        }
    } else if (rider->lean > lean) {
        rider->lean -= step;
        if (rider->lean < 0) {
            rider->lean = 0;
        }
    }
    lean = rider->lean;
    if (lean > SNOW_MAX_LEAN) {
        rider->tilt.vy = (SNOW_MAX_LEAN - lean) * 8;
        lean = SNOW_MAX_LEAN;
    } else {
        rider->tilt.vy = 0;
    }
    SnowBlendPose(g_SnowPoseFrom, SNOW_POSE_LEAN_LEFT, &g_SnowOffsetFrom, SNOW_OFFSET_LEAN_LEFT, lean << 7);
    if (rider->lean > SNOW_MAX_LEAN) {
        rider->carve += rider->lean >> 5;
    } else if (rider->carve != 0) {
        rider->carve--;
    }
    SnowSteerRider(rider, -rider->lean, work);
    SnowAlignYawToVel(rider);
    if (SnowAboveThreshold(rider)) {
        rider->state.value = SNOW_STATE_SPIN_LEFT;
    } else if ((g_SnowPressedButtons & SNOW_PAD_JUMP) && rider->airborneTicks < 8) {
        rider->state.value = SnowGetSteerMode(rider);
    } else if (rider->lean == 0) {
        rider->state.value = g_SnowButtons & SNOW_PAD_RIGHT ? SNOW_STATE_TURN_RIGHT : SNOW_STATE_IDLE;
    } else if ((g_SnowButtons & SNOW_PAD_BRAKE) && rider->speed > 256) {
        rider->state.value = SNOW_STATE_CROUCH;
    } else if (rider->speed < 256 && (g_SnowButtons & SNOW_PAD_UP)) {
        rider->state.value = SNOW_STATE_PUSH;
    }
}

void SnowStateTurnRight(SnowRider* rider, s32 init, SnowRiderWork* work) {
    s32* dst;
    s32* src;
    s32 i;
    s32 lean;
    s32 step;

    if (init) {
#ifndef SNOW_SECOND_COURSE
        rider->normal.pad = 0;
#endif
        rider->lean = 0;
        rider->carve = 0;
#ifdef SNOW_SECOND_COURSE
        rider->normal.pad = 0;
#endif
        dst = g_SnowPoseFrom;
        src = SNOW_POSE_UPRIGHT;
        for (i = SNOW_POSE_WORDS; --i != -1;) {
            *dst++ = *src++;
        }
        g_SnowOffsetFrom = g_SnowOffset;
    }
    if (g_SnowButtons & SNOW_PAD_RIGHT) {
        lean = g_SnowButtons & SNOW_PAD_SHARP ? SNOW_SHARP_LEAN : SNOW_MAX_LEAN;
    } else {
        lean = 0;
    }
    step = 1;
    if (g_SnowButtons & SNOW_PAD_SHARP) {
        step = 2;
    }
    if (lean == 0) {
        step *= 2;
    }
    if (rider->lean < lean) {
        rider->lean += step;
        if (rider->lean > lean) {
            rider->lean = lean;
        }
    } else if (rider->lean > lean) {
        rider->lean -= step;
        if (rider->lean < 0) {
            rider->lean = 0;
        }
    }
    lean = rider->lean;
    if (lean > SNOW_MAX_LEAN) {
        rider->tilt.vy = (lean - SNOW_MAX_LEAN) * 8;
        lean = SNOW_MAX_LEAN;
    } else {
        rider->tilt.vy = 0;
    }
    SnowBlendPose(g_SnowPoseFrom, SNOW_POSE_LEAN_RIGHT, &g_SnowOffsetFrom, SNOW_OFFSET_LEAN_RIGHT, lean << 7);
    if (rider->lean > SNOW_MAX_LEAN) {
        rider->carve += rider->lean >> 5;
    } else if (rider->carve != 0) {
        rider->carve--;
    }
    SnowSteerRider(rider, rider->lean, work);
    SnowAlignYawToVel(rider);
    if (SnowAboveThreshold(rider)) {
        rider->state.value = SNOW_STATE_SPIN_RIGHT;
    } else if ((g_SnowPressedButtons & SNOW_PAD_JUMP) && rider->airborneTicks < 8) {
        rider->state.value = SnowGetSteerMode(rider);
    } else if (rider->lean == 0) {
        rider->state.value = g_SnowButtons & SNOW_PAD_LEFT ? SNOW_STATE_TURN_LEFT : SNOW_STATE_IDLE;
    } else if ((g_SnowButtons & SNOW_PAD_BRAKE) && rider->speed > 256) {
        rider->state.value = SNOW_STATE_CROUCH;
    } else if (rider->speed < 256 && (g_SnowButtons & SNOW_PAD_UP)) {
        rider->state.value = SNOW_STATE_PUSH;
    }
}

s32 SnowGetSteerMode(SnowRider* rider) {
    if (rider->speed > 1024) {
        if (g_SnowSurfaceType & SNOW_SURFACE_SLIPPERY) {
            return SNOW_STATE_TRICK;
        }
        if (g_SnowCourse->flags[g_SnowSegment] & 1) {
            return SNOW_STATE_TRICK;
        }
    }
    if (g_SnowButtons & SNOW_PAD_LEFT) {
        return SNOW_STATE_JUMP_LEFT;
    }
    if (g_SnowButtons & SNOW_PAD_RIGHT) {
        return SNOW_STATE_JUMP_RIGHT;
    }
    return SNOW_STATE_JUMP;
}

// Turns the direction of the ride, less at a high speed and in the air. Sharp turns slow the rider down.
static inline void SnowSteer(SnowRider* rider, s32 steer, SnowRiderWork* work) {
    s32 speedSq;
    s32 sinVal;
    s32 cosVal;
    s32 absSteer;
    s32 drag;
    u16* sc;

    if (rider->airborneTicks >= 25) {
        return;
    }

    speedSq = (rider->speed * rider->speed) >> 15;
    steer = (steer * (384 - speedSq)) / 384;
    if (rider->airborneTicks >= 9) {
        steer = (steer * (24 - rider->airborneTicks)) >> 4;
    }

    sc = g_SnowSinCos[(steer >> 2) & 0xfff];
    sinVal = sc[SNOW_SIN];
    cosVal = sc[SNOW_COS];

    work->matrix.m[0][1] = 0;
    work->matrix.m[1][0] = 0;
    work->matrix.m[1][1] = 0x1000;
    work->matrix.m[1][2] = 0;
    work->matrix.m[2][1] = 0;
    work->matrix.m[0][2] = sinVal;
    work->matrix.m[0][0] = cosVal;
    work->matrix.m[2][2] = cosVal;
    work->matrix.m[2][0] = -sinVal;

    ApplyMatrixLV(&work->matrix, (VECTOR*)&rider->velocityX, &work->vector);

    absSteer = steer < 0 ? -steer : steer;
    speedSq = (0x4000 - ((speedSq * absSteer) >> 4)) >> 2;
    rider->velocityX = (speedSq * work->vector.vx) >> 12;
    rider->velocityZ = (speedSq * work->vector.vz) >> 12;
}

void SnowSteerRider(SnowRider* rider, s32 steer, SnowRiderWork* work) { SnowSteer(rider, steer, work); }

s32 SnowAboveThreshold(SnowRider* rider) {
#ifdef SNOW_SECOND_COURSE
    if (rider->airborneTicks) {
        return 0;
    }
#endif
    return rider->lean > 140 - ((rider->speed * rider->speed) >> 16);
}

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
void SnowStateTumble(SnowRider* rider, s32 init, SnowRiderWork* work) {
    s32 turn;
    s32 drift;

    if (init) {
        rider->drift = rider->state.bytes[0] == 8 ? -24 : 24;
        rider->tilt.vy = 0;
        rider->normal.pad = 0;
        rider->velocityX = SNOW_TUMBLE_SPEED(rider->velocityX);
        rider->velocityZ = SNOW_TUMBLE_SPEED(rider->velocityZ);
        g_SnowCrashCount++;
    }
    if (g_SnowButtons & SNOW_PAD_LEFT) {
        turn = -((rand() & 0xF) + 4);
    } else if (g_SnowButtons & SNOW_PAD_RIGHT) {
        turn = (rand() & 0xF) + 4;
    } else {
        turn = 0;
    }
    SnowYawMatrix(turn + rider->drift, &work->matrix);
    ApplyMatrixLV(&work->matrix, (VECTOR*)&rider->velocityX, (VECTOR*)&rider->velocityX);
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
void SnowStatePush(SnowRider* rider, s32 init, SnowRiderWork* work) {
    s16 turn;
    s16 step;

    if (init) {
        rider->normal.pad = 1;
    }
    if (g_SnowScriptFlag) {
        work->vector.vx = 0;
        work->vector.vy = 0;
        work->vector.vz = -0x3000;
        SnowYawMatrix(rider->heading, &work->matrix);
        ApplyMatrixLV(&work->matrix, &work->vector, &work->vector);
        rider->velocityX += work->vector.vx;
        rider->velocityZ += work->vector.vz;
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
        SnowYawMatrix(turn, &work->matrix);
        ApplyMatrixLV(&work->matrix, (VECTOR*)&rider->velocityX, (VECTOR*)&rider->velocityX);
    }
    g_SnowBranch = rider->speed >= 256 || !(g_SnowButtons & SNOW_PAD_UP);
    SnowRunScript();
    if (rider->state.bytes[0] != 2) {
        rider->normal.pad = 0;
    }
}

void SnowStateWait(SnowRider* rider, s32 init) {
    if (init) {
        g_SnowBranch = g_SnowCrashVariant;
        rider->velocityX = 0;
        rider->velocityZ = 0;
        rider->flags |= SNOW_RIDER_STOPPED;
    }

    SnowRunScript();

    if (g_SnowScriptFlag) {
        rider->heading = SnowStepAngle(g_SnowTrackYaw, rider->heading, 0x10);
    }
}

void SnowStateHold(SnowRider* rider, s32 init) {
    if (init) {
        rider->velocityZ = 0;
        rider->velocityX = 0;
        rider->flags |= SNOW_RIDER_STOPPED;
    }
    g_SnowBranch = (g_SnowButtons >> 12) & 1;
    SnowRunScript();
}

void SnowStateCrouch(SnowRider* rider, s32 init) {
    s32 target;
    s32 crouch;

    if (init) {
        rider->drift = 0;
        rider->lean = 0;
        rider->normal.pad = 4;
    }

    crouch = rider->lean;
    if (g_SnowButtons & SNOW_PAD_BRAKE) {
        target = (rider->drift == 0) ? 0x20 : 0;
    } else {
        target = 0;
    }

    if (crouch < target) {
        crouch += 2;
    } else if (crouch > target) {
        crouch -= 2;
        if (crouch < 0) {
            crouch = 0;
        }
    }
    rider->lean = crouch;

    SnowBlendPose(SNOW_POSE_RISE, SNOW_POSE_CROUCH, SNOW_OFFSET_RISE, SNOW_OFFSET_CROUCH, -rsin((crouch << 5) + 0x800));
    if (rider->airborneTicks == 0) {
        rider->velocityX -= rider->velocityX >> 5;
        rider->velocityZ -= rider->velocityZ >> 5;
        SnowAlignYawToVel(rider);
    }

    if (rider->lean == 0) {
        rider->state.value = SNOW_STATE_IDLE;
        rider->normal.pad = 0;
    }
}

void SnowStateSpinLeft(SnowRider* rider, s32 init, SnowRiderWork* work) {
    if (init) {
        rider->drift = -128;
        rider->spin = 0;
        rider->spinTicks = 64;
        rider->tilt.vy = 0;
        rider->normal.pad = 0;
        g_SnowCrashCount++;
    }

    SnowSteer(rider, -rider->lean, work);
    SnowUpdateSpin(rider, work);
}

void SnowStateSpinRight(SnowRider* rider, s32 init, SnowRiderWork* work) {
    if (init) {
        rider->drift = 128;
        rider->spin = 0;
        rider->spinTicks = 64;
        rider->tilt.vy = 0;
        rider->normal.pad = 0;
        g_SnowCrashCount++;
    }

    SnowSteer(rider, -rider->lean, work);
    SnowUpdateSpin(rider, work);
}

void SnowUpdateSpin(SnowRider* rider, SnowRiderWork* work) {
    if (rider->speed < 512) {
        rider->spinTicks = 0;
    }
    if (rider->spinTicks != 0) {
        if (rider->drift != rider->spin) {
            rider->spin += rider->drift >> 3;
        }
        rider->spinTicks--;
    } else if (rider->spin != 0) {
        rider->spin -= rider->drift >> 1;
    } else {
        g_SnowTriggerPending[1] = 1;
    }
    rider->heading += rider->spin;
    SnowRunScript();
}

void SnowStateCrash(SnowRider* rider, s32 init) {
    if (init) {
        if (rider->state.bytes[0] == 12) {
            rider->velocityX = -rider->velocityX;
            rider->velocityZ = -rider->velocityZ;
        }
        rider->velocityX >>= 1;
        rider->velocityZ >>= 1;
        rider->tilt.vy = 0;
        rider->normal.pad = 0;
        g_SnowCrashCount += 2;
        g_SnowCrashVariant = (rider->speed > 1280) ? (g_SnowFrameCounter % 3) + 1 : 0;
    }
    if (g_SnowScriptFlag) {
        SnowApplyBrake(rider);
    }
    SnowRunScript();
    SnowAlignYawToVel(rider);
}

void SnowStateSlide(SnowRider* rider, s32 init) {
    if (init) {
        rider->tilt.vy = 0;
        g_SnowCrashCount++;
    }
    SnowApplyBrake(rider);
    SnowRunScript();
    SnowAlignYawToVel(rider);
}

void SnowApplyBrake(SnowRider* rider) {
    if (rider->airborneTicks < 5) {
        rider->velocityX -= rider->velocityX >> 5;
        rider->velocityZ -= rider->velocityZ >> 5;
        if (rider->speed < 384) {
            rider->normal.pad = 3;
        }
        if ((!g_SnowBranch && rider->speed < 256) || rider->stateTicks > 240) {
            rider->normal.pad = 0;
            g_SnowBranch = 1;
        }
    }
}

void SnowStateReady(SnowRider* rider) {
    SnowRunScript();
    if (g_SnowScriptFlag && (g_SnowButtons & SNOW_PAD_UP)) {
        rider->state.value = SNOW_STATE_PUSH;
    }
}

#ifdef SNOW_SECOND_COURSE
void SnowStateStopped(SnowRider* rider) {
    SnowRunScript();
    rider->flags |= SNOW_RIDER_STOPPED;
}

// Brakes while turning, until the rider looks back up the course.
void SnowStateTurnToStop(SnowRider* rider, s32 init) {
    s32 angle;

    if (init) {
        rider->spin = 0;
    }
    if (g_SnowBranch == 0) {
        rider->velocityX -= rider->velocityX >> 4;
        rider->velocityZ -= rider->velocityZ >> 4;
        if (rider->spin < 0x40) {
            rider->spin += 8;
        }
        rider->heading -= rider->spin;
        angle = rider->heading - g_SnowSegYaw.value;
        if (angle < 0) {
            angle = -angle;
        }
        if (((angle + 0x800) & 0xFFF) < 0x40) {
            g_SnowBranch = 1;
            rider->velocityZ = 0;
            rider->velocityX = 0;
            rider->flags |= SNOW_RIDER_STOPPED;
        }
    }
    SnowRunScript();
}
#endif

#ifndef SNOW_SECOND_COURSE
void SnowStateNone(void) {}
#endif

// Mixes two poses into the current one. A weight of 4096 gives the second pose.
void SnowBlendPose(void* poseFrom, void* poseTo, void* offsetFrom, void* offsetTo, s32 weight) {
    s16* from = poseFrom;
    s16* to = poseTo;
    s16* dst;
    s32 i;

    dst = (s16*)g_SnowPose;
    for (i = SNOW_POSE_COMPONENTS; --i != -1;) {
        *dst = *from + (((*to - *from) * weight) >> 12);
        from++;
        to++;
        dst++;
    }
    from = offsetFrom;
    to = offsetTo;
    dst = &g_SnowOffset.vx;
    for (i = 3; --i != -1;) {
        *dst = *from + (((*to - *from) * weight) >> 12);
        from++;
        to++;
        dst++;
    }
}

void SnowAlignYawToVel(SnowRider* rider) {
    if (rider->speed >= 0x80) {
        rider->heading = SnowStepAngle(ratan2(rider->velocityX, rider->velocityZ) + 0x800, rider->heading, 0x10);
    }
}

// Sends the rider up at least a little, otherwise as fast as the fall was.
void SnowStartJumpSfx(void) {
    s32 speed;

    g_SnowRider.state.value = 11;
    speed = g_SnowRider.velocity;
    if (speed < 0) {
        speed = -speed;
    }
    if (speed <= 0x3FFFF) {
        speed = 0x40000;
    }
    g_SnowRider.velocity = speed;
    SnowPlaySfx(2, 0x10C, 0);
}
