//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

void MagicBuildCircle(s32 count, s32 radius) {
    s32 i;
    s32 step = 0x1000 / count;

    for (i = 0; i < count; i++) {
        g_MagicCircleVerts[i].vx = (radius * rcos(i * step)) >> 12;
        g_MagicCircleVerts[i].vy = (radius * rsin(i * step)) >> 12;
        g_MagicCircleVerts[i].vz = 0;
    }
}

void MagicBuildCircleTo(s32 count, s32 radius, SVECTOR* out) {
    s32 i;
    s32 step = 0x1000 / count;

    for (i = 0; i < count; i++) {
        out[i].vx = (radius * rcos(i * step)) >> 12;
        out[i].vy = (radius * rsin(i * step)) >> 12;
        out[i].vz = 0;
    }
}
