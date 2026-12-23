//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include "../snobo/snow.h"

extern u8 g_SnowBranch;
typedef struct {
    s16 value;
} SnowYaw;

extern SnowYaw g_SnowSegYaw;

void SnowRunScript(void);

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
