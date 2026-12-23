//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef SVECTOR KujataWaveRow[16];

extern KujataWaveRow* g_MagicKujataWaveGrid;

void MagicKujataShiftWave(s32 height) {
    s32 i;
    s32 j;

    for (i = 32; i > 0; i--) {
        for (j = 0; j < 16; j++) {
            g_MagicKujataWaveGrid[i][j].vy = g_MagicKujataWaveGrid[i - 1][j].vy;
        }
    }
    for (j = 15; j >= 0; j--) {
        g_MagicKujataWaveGrid[0][j].vy = height;
    }
}
