//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

// Makes the oldest point of the trail the newest one, at the place of the torpedo.
void SubPushTrail(SubTorpedo* torpedo) {
    SVECTOR* last;
    s32 x, y, z;

    x = torpedo->pos.vx;
    last = torpedo->trail[4];
    y = torpedo->pos.vy;
    last->vx = x >> 12;
    z = torpedo->pos.vz;
    last->vy = y >> 12;
    last->vz = z >> 12;

    torpedo->trail[4] = torpedo->trail[3];
    torpedo->trail[3] = torpedo->trail[2];
    torpedo->trail[2] = torpedo->trail[1];
    torpedo->trail[1] = torpedo->trail[0];
    torpedo->trail[0] = last;
}
