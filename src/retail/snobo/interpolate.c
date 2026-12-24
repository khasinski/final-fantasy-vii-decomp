//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

// The blend factor is fixed point, with 4096 representing the target pose.
static inline void SnowBlend(s16* from, s16* to, s16* dst, s32 count, s32 weight) {
    while (--count != -1) {
        *dst = *from + (((*to - *from) * weight) >> 12);
        from++;
        to++;
        dst++;
    }
}

void SnowUpdatePose(void) {
    s32 weight;

    if (g_SnowPoseFramesLeft) {
        g_SnowPoseFramesLeft--;
        weight = g_SnowPoseCurve(((g_SnowPoseFrames - g_SnowPoseFramesLeft) << 12) / g_SnowPoseFrames);
        if (weight < 0) {
            weight = 0;
        } else if (weight > 4096) {
            weight = 4096;
        }
#ifdef SNOW_VARIABLE_POSE
        SnowBlend(g_SnowPoseFrom.values, g_SnowPoseTo.values, g_SnowPose.values, g_SnowScriptData->poseComponents,
                  weight);
#else
        SnowBlend(g_SnowPoseFrom.values, g_SnowPoseTo.values, g_SnowPose.values, SNOW_POSE_ANGLES, weight);
#endif
        SnowBlend(&g_SnowOffsetFrom.vx, &g_SnowOffsetTo.vx, &g_SnowOffset.vx, 3, weight);
    }
}

s32 SnowLinear(s32 t) { return t; }

s32 SnowEaseInOut(s32 t) { return (rsin((t >> 2) * 2 - 1024) + 4096) >> 1; }

s32 SnowEaseIn(s32 t) { return 4096 - rsin((t >> 2) + 1024); }

s32 SnowEaseOut(s32 t) { return -rsin((t >> 2) + 2048); }

void SnowResetScript(void) {
    g_SnowPoseFramesLeft = 0;
    g_SnowSlideSound = 0;
    g_SnowSlideVolume = 127;
}

#ifdef SNOW_VARIABLE_POSE
void SnowPullTrigger(s32 trigger) { g_SnowTriggerPending[trigger] = 1; }
#endif
