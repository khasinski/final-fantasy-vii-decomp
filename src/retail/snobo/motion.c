//! PSYQ=3.3 CC1=2.7.2 G=8 COMM=true

#include "snow.h"

// Keep the macro boundary for the original store and branch scheduling.
#define SNOW_LAND() do { g_SnowTriggerPending[0] = 1; } while (0)

void SnowUpdateJump(SnowRider* rider) {
    rider->velocity += rider->gravity;
    rider->position.vy += rider->velocity;
#ifdef SNOW_SECOND_COURSE
    if ((g_SnowCourse->flags[g_SnowSegment] & 0x20) && !rider->airborneTicks) {
        rider->position.vy = rider->ground;
    }
#endif
    if (rider->surface >= 0 && rider->position.vy > rider->ground) {
        rider->position.vy = rider->ground;
        rider->gravity = rider->velocity;
        rider->velocity = 0;
        rider->airborneTicks = 0;
        SNOW_LAND();
        if (rider->gravity > 4096) {
            rider->gravity -= 4096;
        } else {
            rider->gravity = 4096;
        }
    } else {
        rider->gravity = 4096;
        rider->airborneTicks++;
    }
}

// One turn is 4096 units. At exactly half a turn, step in the negative direction.
int SnowStepAngle(int target, int current, int limit) {
    int delta = (target & 4095) - (current & 4095);
    if (delta < 0) {
        delta += 4096;
    }
    if (delta >= 2048) {
        delta -= 4096;
        if (delta < -limit) {
            delta = -limit;
        }
    } else if (limit < delta) {
        delta = limit;
    }
    return (current + delta) & 4095;
}
