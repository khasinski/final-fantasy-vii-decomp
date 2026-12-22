//! PSYQ=3.3 CC1=2.6.3

#include "camera.h"

// CATASTRO and ODIN1 store a signed pass count and an independent
// unsigned weight. A zero low byte keeps the motion entirely linear.
s32 MagicEaseCamera(s32 progress, s32 strength) {
    s32 linear = progress;
    s32 count;
    s32 i;

    count = strength >> 8;
    if (count > 0) {
        for (i = 0; i < count; i++) {
            progress = rsin(progress / 4);
        }
    } else {
        progress = 4096 - progress;
        for (i = 0; i < -count; i++) {
            progress = rsin(progress / 4);
        }
        progress = 4096 - progress;
    }

    count = strength & 255;
    i = linear;
    return (progress * count + i * (256 - count)) >> 8;
}
