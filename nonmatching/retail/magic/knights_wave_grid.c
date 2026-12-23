//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct KnightsWaveGrid {
    SVECTOR verts[17][32];
    u8 pad[0x10100 - sizeof(SVECTOR) * 17 * 32];
    u32 colors[16];
} KnightsWaveGrid;

extern KnightsWaveGrid* g_MagicKnightsGrid;
extern s32 MagicEase(s32 t, s32 mode);

void MagicKnightsUpdateWaveGrid(s32 height, s32 c0, s32 c1) {
    s32 k = (height << 12) / 2500;
    s32 i;
    s32 j;

    for (i = 0; i < 16; i++) {
        s32 e = MagicEase((i << 12) / 15, -1023);
        s16 y = (height * (0x1000 - e)) >> 12;
        s32 c;

        for (j = 0; j < 32; j++) {
            g_MagicKnightsGrid->verts[i][j].vy = y;
        }

        c = c0 + (((c1 - c0) * ((k * e) >> 12)) >> 12);
        g_MagicKnightsGrid->colors[i] = 0x3C000000 | (c << 16) | (c << 8) | c;
    }
}
