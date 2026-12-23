//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern SVECTOR g_MagicPhoenixGrid[33][16];

void MagicPhoenixSetWaveHeight(s32 head, s32 len, s32 amp) {
    s32 i;
    s32 j;
    s32 y;

    for (i = 0; i < 33; i++) {
        y = 0;
        if (i <= head && head - i < len) {
            y = (((head - i) & 7) == 0) ? amp : 0;
        }
        for (j = 15; j >= 0; j--) {
            g_MagicPhoenixGrid[i][j].vy = y;
        }
    }
}
