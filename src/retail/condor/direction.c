//! PSYQ=3.3
#include "condor.h"

// Turns a step on the map into an angle, 0x1000 for the whole circle.
s16 CondorDirToAngle(s16* vel) {
    s16 x;
    s16 y;
    s16 angle; // first whether it goes to the left
    s32 up;
    s16 quarter;

    up = 0;
    angle = 0;
    x = vel[0];
    if (x < 0) {
        x = -x;
        angle = 1;
    }
    y = vel[1];
    if (y < 0) {
        y = -y;
        up = 2;
    }
    quarter = angle | up;
    switch (quarter) {
    case 0:
        if (x == 0x100) {
            angle = (y << 1) + 0xC00;
        } else {
            angle = 0x1000 - (x << 1);
        }
        break;
    case 1:
        if (y == 0x100) {
            angle = (x << 1);
        } else {
            angle = 0x400 - (y << 1);
        }
        break;
    case 2:
        if (y == 0x100) {
            angle = (x << 1) + 0x800;
        } else {
            angle = 0xC00 - (y << 1);
        }
        break;
    case 3:
        if (x == 0x100) {
            angle = (y << 1) + 0x400;
        } else {
            angle = 0x800 - (x << 1);
        }
        break;
    default:
        angle = 0;
        break;
    }
    return angle;
}
