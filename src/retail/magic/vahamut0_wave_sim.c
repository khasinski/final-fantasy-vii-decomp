//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct Vahamut0WaveGrid {
    SVECTOR verts[33][16];
    u8 pad[0x10080 - sizeof(SVECTOR) * 33 * 16];
    s32 heights[33];
    s32 vels[33];
    CVECTOR colors[33];
} Vahamut0WaveGrid;

extern Vahamut0WaveGrid* g_MagicVahamut0WaveGrid;
extern CVECTOR g_MagicVahamut0WaveBaseColor;

extern s32 MagicEase(s32 t, s32 mode);

void MagicVahamut0WaveStep(void) {
    s32 i;
    s32 j;

    for (i = 0; i < 33; i++) {
        s32 p;

        g_MagicVahamut0WaveGrid->heights[i] += g_MagicVahamut0WaveGrid->vels[i];
        if (g_MagicVahamut0WaveGrid->heights[i] > 0) {
            g_MagicVahamut0WaveGrid->heights[i] = 0;
        }

        for (j = 0; j < 16; j++) {
            g_MagicVahamut0WaveGrid->verts[i][j].vy = g_MagicVahamut0WaveGrid->heights[i] >> 10;
        }

        g_MagicVahamut0WaveGrid->vels[i] += 1500;
        g_MagicVahamut0WaveGrid->vels[i] +=
            (MagicEase(rsin(i * 32 + 1024), -960) * 5000) >> 12;

        if (-g_MagicVahamut0WaveGrid->verts[i][0].vy < 500) {
            p = 0x1000 + ((g_MagicVahamut0WaveGrid->verts[i][0].vy << 12) / 500);
        } else {
            p = 0;
        }
        DpqColor(&g_MagicVahamut0WaveBaseColor, p, &g_MagicVahamut0WaveGrid->colors[i]);
    }
}

void MagicVahamut0WaveImpulse(s32 impulse) {
    s32 i;

    for (i = 0; i < 33; i++) {
        g_MagicVahamut0WaveGrid->vels[i] -= (rsin(i * 32 + 1024) * impulse) >> 12;
    }
}
