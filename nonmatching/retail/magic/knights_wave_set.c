//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct KnightsWaveGrid {
    SVECTOR verts[16][32];
    u8 pad1000[0xF100];
    u32 colors[16];
} KnightsWaveGrid;

extern KnightsWaveGrid* g_MagicKnightsWaveGrid;
s32 MagicKnightsEase(s32 t, s32 curve);

void MagicKnightsSetWaveGrid(s32 height, s32 minCol, s32 maxCol) {
    s32 i;
    s32 j;
    s32 scale;
    s32 ease;
    s32 y;
    s32 col;

    scale = (height << 12) / 2500;
    for (i = 0; i < 16; i++) {
        ease = MagicKnightsEase((i << 12) / 15, -1023);
        y = (height * (0x1000 - ease)) >> 12;
        for (j = 0; j < 32; j++) {
            g_MagicKnightsWaveGrid->verts[i][j].vy = y;
        }
        col = minCol + (((maxCol - minCol) * ((scale * ease) >> 12)) >> 12);
        g_MagicKnightsWaveGrid->colors[i] = 0x3C000000 | (col << 16) | (col << 8) | col;
    }
}
