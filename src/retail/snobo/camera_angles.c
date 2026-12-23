//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

extern s16 g_SnowCameraTargetPitch;
extern s16 g_SnowCameraPitch;
extern s16 g_SnowCameraTargetYaw;
extern s16 g_SnowCameraYaw;

void SnowUpdateCameraAngles(void) {
    s32 delta;
    s32 step;

    delta = g_SnowCameraTargetPitch - g_SnowCameraPitch;
    if (delta != 0) {
        step = (delta < 0 ? -delta : delta) >> 3;
        if (step == 0) {
            step = 1;
        }
        if (delta < 0) {
            step = -step;
        }
        g_SnowCameraPitch += step;
    }

    delta = g_SnowCameraTargetYaw - g_SnowCameraYaw;
    if (delta != 0) {
        step = (delta < 0 ? -delta : delta) >> 2;
        if (step == 0) {
            step = 1;
        }
        if (delta < 0) {
            step = -step;
        }
        g_SnowCameraYaw += step;
    }
}
