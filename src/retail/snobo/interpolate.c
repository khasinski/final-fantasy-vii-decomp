//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

extern s16 g_SnowScriptParam;
extern s16 g_SnowScriptParam2;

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
        SnowBlend((s16*)g_SnowPoseFrom, (s16*)g_SnowPoseTo, (s16*)g_SnowPose, g_SnowScriptData->poseComponents, weight);
#else
        SnowBlend((s16*)g_SnowPoseFrom, (s16*)g_SnowPoseTo, (s16*)g_SnowPose, 57, weight);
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
    g_SnowScriptParam = 0;
    g_SnowScriptParam2 = 127;
}

#ifdef SNOW_VARIABLE_POSE
void SnowSignalTrigger(s32 slot) { g_SnowTriggerPending[slot] = 1; }
#endif
