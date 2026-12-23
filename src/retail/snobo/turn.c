//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

#define SNOW_PAD_SHARP 0xC // L1 and R1
#define SNOW_PAD_JUMP 0x40
#define SNOW_PAD_UP 0x1000
#define SNOW_PAD_RIGHT 0x2000
#define SNOW_PAD_BRAKE 0x4080
#define SNOW_PAD_LEFT 0x8000
#define SNOW_MAX_LEAN 0x20
#define SNOW_SHARP_LEAN 0x80

#ifdef SNOW_VARIABLE_POSE
#define SNOW_POSE_WORDS g_SnowScriptData->poseWords
#define SNOW_POSE_UPRIGHT g_SnowScriptData->upright.pose
#define SNOW_LEAN_LEFT_POSE g_SnowScriptData->leanLeft.pose, &g_SnowOffsetFrom, g_SnowScriptData->leanLeft.offset
#define SNOW_LEAN_RIGHT_POSE g_SnowScriptData->leanRight.pose, &g_SnowOffsetFrom, g_SnowScriptData->leanRight.offset
#else
#ifdef RETAIL_JP
#define SNOW_UPRIGHT 97
#define SNOW_LEAN_RIGHT 23
#define SNOW_LEAN_LEFT 30
#else
#define SNOW_UPRIGHT 65
#define SNOW_LEAN_RIGHT 20
#define SNOW_LEAN_LEFT 21
#endif
#define SNOW_POSE_WORDS LEN(g_SnowPoses[0])
#define SNOW_POSE_UPRIGHT g_SnowPoses[SNOW_UPRIGHT]
#define SNOW_LEAN_LEFT_POSE g_SnowPoses[SNOW_LEAN_LEFT], &g_SnowOffsetFrom, g_SnowOffsets[SNOW_LEAN_LEFT]
#define SNOW_LEAN_RIGHT_POSE g_SnowPoses[SNOW_LEAN_RIGHT], &g_SnowOffsetFrom, g_SnowOffsets[SNOW_LEAN_RIGHT]
extern s32 g_SnowPoses[][29];
extern s16 g_SnowOffsets[][3];
#endif

extern u32 g_SnowButtons;
extern u32 g_SnowPressedButtons;

s32 SnowAboveThreshold(SnowRider* rider);
s32 SnowGetSteerMode(SnowRider* rider);
void SnowSteerRider(SnowRider* rider, s32 steer, void* work);
void SnowAlignYawToVel(SnowRider* rider);
void SnowBlendPose(s32* poseA, s32* poseB, SVECTOR* offsetA, s16* offsetB, s32 weight);

void SnowStateTurnLeft(SnowRider* rider, s32 init, void* work) {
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
    SnowBlendPose(g_SnowPoseFrom, SNOW_LEAN_LEFT_POSE, lean << 7);
    if (rider->lean > SNOW_MAX_LEAN) {
        rider->carve += rider->lean >> 5;
    } else if (rider->carve != 0) {
        rider->carve--;
    }
    SnowSteerRider(rider, -rider->lean, work);
    SnowAlignYawToVel(rider);
    if (SnowAboveThreshold(rider)) {
        rider->state.value = 23;
    } else if ((g_SnowPressedButtons & SNOW_PAD_JUMP) && rider->airborneTicks < 8) {
        rider->state.value = SnowGetSteerMode(rider);
    } else if (rider->lean == 0) {
        rider->state.value = g_SnowButtons & SNOW_PAD_RIGHT ? 18 : 1;
    } else if ((g_SnowButtons & SNOW_PAD_BRAKE) && rider->speed > 256) {
        rider->state.value = 22;
    } else if (rider->speed < 256 && (g_SnowButtons & SNOW_PAD_UP)) {
        rider->state.value = 2;
    }
}

void SnowStateTurnRight(SnowRider* rider, s32 init, void* work) {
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
    SnowBlendPose(g_SnowPoseFrom, SNOW_LEAN_RIGHT_POSE, lean << 7);
    if (rider->lean > SNOW_MAX_LEAN) {
        rider->carve += rider->lean >> 5;
    } else if (rider->carve != 0) {
        rider->carve--;
    }
    SnowSteerRider(rider, rider->lean, work);
    SnowAlignYawToVel(rider);
    if (SnowAboveThreshold(rider)) {
        rider->state.value = 24;
    } else if ((g_SnowPressedButtons & SNOW_PAD_JUMP) && rider->airborneTicks < 8) {
        rider->state.value = SnowGetSteerMode(rider);
    } else if (rider->lean == 0) {
        rider->state.value = g_SnowButtons & SNOW_PAD_LEFT ? 17 : 1;
    } else if ((g_SnowButtons & SNOW_PAD_BRAKE) && rider->speed > 256) {
        rider->state.value = 22;
    } else if (rider->speed < 256 && (g_SnowButtons & SNOW_PAD_UP)) {
        rider->state.value = 2;
    }
}
