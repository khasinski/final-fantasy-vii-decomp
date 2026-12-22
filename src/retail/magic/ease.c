//! PSYQ=3.3 CC1=2.6.3

#include "camera.h"

// The high byte of the magnitude counts quarter-sine passes. The low
// byte selects the blend with the original linear progress (0..4096).
s32 MagicEaseCamera(s32 progress, s32 strength) {
    s32 linear = progress;
    s32 count;
    s32 i;

    if (strength > 0) {
        count = strength >> 8;
        for (i = 0; i < count; i++) {
            progress /= 4;
            progress = rsin(progress);
        }
#ifdef CAM_EASE_ZERO
    } else if (strength < 0) {
#else
    } else {
#endif
        strength = -strength;
        count = strength >> 8;
        progress = 4096 - progress;
        for (i = 0; i < count; i++) {
            progress /= 4;
            progress = rsin(progress);
        }
        progress = 4096 - progress;
#ifdef CAM_EASE_ZERO
    } else {
        return progress;
#endif
    }

    count = (strength & 255) + 1;
    i = linear;
    return (progress * count + i * (256 - count)) >> 8;
}
