//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include "../snobo/camera.h"

void SnowCalcCameraFixed(SnowCamWork* work);

// Pulls the camera away from the rider who has reached the goal.
void Snow2UpdateReplayState(SnowCamWork* work) {
    s16 speed = g_SnowCamPreset.rot.pad; // kept in the spare half of the rotation

    if (g_SnowCamPreset.rot.pad < 0x40) {
        speed++;
        g_SnowCamPreset.rot.pad = speed;
    }
    g_SnowCamPreset.rot.vy -= speed >> 4;
    if (g_SnowCamPreset.offset.vy > 0x30) {
        g_SnowCamPreset.offset.vy--;
    }
    if (g_SnowCamPreset.offset.vz > 0x100) {
        g_SnowCamPreset.offset.vz--;
    }
    SnowCalcCameraFixed(work);
}
