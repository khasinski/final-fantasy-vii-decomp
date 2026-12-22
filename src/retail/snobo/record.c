//! PSYQ=3.3 CC1=2.7.2 G=8 COMM=true

#include "snow.h"

// Only the later SNOBO2 builds read the pose length from the script data.
void SnowCopyPose(s32* dst, const s32* src) {
    s32 i;
#ifdef SNOW_VARIABLE_POSE
    s32 words = g_SnowScriptData->poseWords;
#else
    s32 words = 29;
#endif

    for (i = words; --i != -1;) {
        *dst++ = *src++;
    }
}
