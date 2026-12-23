//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern u16 g_MagicPicture[0x800];

// Grey and inverted.
void MagicInvertPicture(void) {
    s32 i;
    u16 mask;
    u16 r;
    u16 g;
    u16 b;
    s32 level;
    u16 grey;

    for (i = 0; i < 0x800; i++) {
        mask = g_MagicPicture[i] & 0x8000;
        r = g_MagicPicture[i] & 0x1F;
        g = (g_MagicPicture[i] >> 5) & 0x1F;
        b = (g_MagicPicture[i] >> 10) & 0x1F;
        grey = level = (r * 3 + g * 4 + b + 4) / 8;
        if (grey != 0) {
            grey = 0x1F - level;
        } else if (mask) {
            grey = 0x1F;
        }
        g_MagicPicture[i] = grey | (mask | (grey << 10) | (grey << 5));
    }
}
