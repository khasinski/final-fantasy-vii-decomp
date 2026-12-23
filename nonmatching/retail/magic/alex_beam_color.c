//! PSYQ=3.3 CC1=2.6.3
#include "alex.h"

u32 MagicCalcBeamColor(s32 t) {
    s32 r;
    s32 g;
    s32 b;
    s32 s;

    if (t < 0x555) {
        s = t * 3;
        r = (-(s * 0x80) >> 12) + 0x80;
        g = (-(s * 0x40) >> 12) + 0x80;
        b = 0x80;
    } else {
        t -= 0x555;
        if (t < 0x555) {
            s = t * 3;
            r = (s * 0x20) >> 12;
            g = (-(s * 0x40) >> 12) + 0x40;
            b = (-(s * 0x40) >> 12) + 0x80;
        } else {
            t -= 0x555;
            if (t < 0x555) {
                s = t * 3;
                r = (-(s * 0x20) >> 12) + 0x20;
                g = 0;
                b = (-(s * 0x40) >> 12) + 0x40;
            } else {
                return 0;
            }
        }
    }
    return (r & 0xFF) | ((g & 0xFF) << 8) | ((b & 0xFF) << 16);
}
