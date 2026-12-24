//! PSYQ=3.3 CC1=2.6.3
#include "queig.h"

void MagicSetRockShape(SVECTOR* shape) {
    s32 i;

    for (i = 0; i < ROCK_VERTICES; i++) {
        MODEL_VERTICES(g_MagicRockModel)[i] = shape[i];
    }
}

void MagicSetRockChange(SVECTOR* from, SVECTOR* to, SVECTOR* change) {
    s32 i;

    for (i = 0; i < ROCK_VERTICES; i++) {
        change[i].vx = to[i].vx - from[i].vx;
        change[i].vy = to[i].vy - from[i].vy;
        change[i].vz = to[i].vz - from[i].vz;
    }
}
