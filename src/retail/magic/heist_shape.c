//! PSYQ=3.3 CC1=2.6.3
#include "heist.h"

void MagicSetShape(SVECTOR* shape) {
    s32 i;

    for (i = 0; i < SHAPE_VERTICES; i++) {
        g_MagicVertices[i] = shape[i];
    }
}

void MagicSubShape(SVECTOR* from, SVECTOR* to, SVECTOR* change) {
    s32 i;

    for (i = 0; i < SHAPE_VERTICES; i++) {
        change[i].vx = to[i].vx - from[i].vx;
        change[i].vy = to[i].vy - from[i].vy;
        change[i].vz = to[i].vz - from[i].vz;
    }
}
