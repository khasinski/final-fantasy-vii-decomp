//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

typedef struct {
    /* 0x00 */ u8 pad00[0x20];
    /* 0x20 */ VECTOR velocity;
} SnowRideWork;

#define SNOW_SURFACE_SLIPPERY 8

extern u8 g_SnowCourseState;
#ifdef SNOW_SECOND_COURSE
extern s16 g_SnowSpecialFlag;
#endif

// The slope speeds the rider up along the ground, less the faster it goes. In
// the air only the drag is left.
void SnowUpdateRiderPhysics(SnowRider* rider, SnowRideWork* work) {
    s32 push;
    s32 x;
    s32 z;
    s32 sum;
#ifdef SNOW_SECOND_COURSE
    s32 pushX;
    s32 pushZ;
#else
    s32 currentX;
    s32 currentZ;
    s32 velocityX;
    s32 velocityZ;
#endif

    if (!(rider->flags & SNOW_RIDER_STOPPED)) {
        if (rider->airborneTicks <= 0) {
#ifdef SNOW_SECOND_COURSE
            push = rider->normal.vx >> rider->normal.pad;
            pushX = push;
            if ((push ^ rider->velocityX) >= 0) {
                pushX = push - push * rider->speed / 2048;
            }
            push = rider->normal.vz >> rider->normal.pad;
            pushZ = push;
            if ((push ^ rider->velocityZ) >= 0) {
                pushZ = push - push * rider->speed / 2048;
            }
            if (g_SnowSpecialFlag) {
                pushX *= 2;
                pushZ *= 2;
            }
            rider->velocityX += pushX;
            rider->velocityZ += pushZ;
#else
            push = rider->normal.vx >> rider->normal.pad;
            currentX = rider->velocityX;
            if ((push ^ currentX) < 0) {
                velocityX = currentX + push;
            } else {
                velocityX = currentX + (push - push * rider->speed / 2048);
            }
            rider->velocityX = velocityX;
            push = rider->normal.vz >> rider->normal.pad;
            currentZ = rider->velocityZ;
            if ((push ^ currentZ) < 0) {
                velocityZ = currentZ + push;
            } else {
                velocityZ = currentZ + (push - push * rider->speed / 2048);
            }
            rider->velocityZ = velocityZ;
#endif
            if (!(rider->state.bytes[0] >= 3 && rider->state.bytes[0] <= 6) && (g_SnowCourseState & SNOW_SURFACE_SLIPPERY)) {
                rider->gravity = 0;
                rider->velocity = rider->speed;
            }
        } else {
            push = 16 - (rider->airborneTicks >> 2);
            if (push < 6) {
                push = 6;
            }
            rider->velocityX -= rider->velocityX >> push;
            rider->velocityZ -= rider->velocityZ >> push;
        }
        work->velocity.vx = rider->velocityX;
        work->velocity.vy = 0;
        work->velocity.vz = rider->velocityZ;
        VectorNormal(&work->velocity, &rider->direction);
        rider->position.vx += rider->velocityX;
        rider->position.vz += rider->velocityZ;
    }
    x = rider->velocityX >> 8;
    z = rider->velocityZ >> 8;
    x *= x;
    z *= z;
    sum = x + z;
    if (sum != 0) {
        rider->speed = SquareRoot0(sum);
    } else {
        rider->speed = 0;
    }
}
