//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

void MagicShiftWaveGrid(s16 height) {
    s32 row;
    s32 col;

    for (row = 32; row > 0; row--) {
        for (col = 0; col < 16; col++) {
            g_MagicWaveGrid->verts[row][col].vy = g_MagicWaveGrid->verts[row - 1][col].vy;
        }
    }
    for (col = 15; col >= 0; col--) {
        g_MagicWaveGrid->verts[0][col].vy = height;
    }
}
