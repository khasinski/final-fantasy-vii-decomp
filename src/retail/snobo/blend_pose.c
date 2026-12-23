//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

#ifdef SNOW_VARIABLE_POSE
#define SNOW_POSE_COMPONENTS g_SnowScriptData->poseComponents
#else
#define SNOW_POSE_COMPONENTS 57
#endif

#ifndef SNOW_SECOND_COURSE
void SnowStateNone(void) {}
#endif

// Mixes two poses into the current one. A weight of 4096 gives the second pose.
void SnowBlendPose(s16* from, s16* to, s16* offsetFrom, s16* offsetTo, s32 weight) {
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
