//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct KnightsWaveGrid {
    SVECTOR verts[17][32];
    u8 pad[0x10100 - sizeof(SVECTOR) * 17 * 32];
    u32 colors[16];
} KnightsWaveGrid;

extern KnightsWaveGrid* g_MagicKnightsGrid;

s32 MagicKnightsGroundHeight(s32 dist) {
    s32 ring;
    s32 y0;
    s32 y1;

    dist /= 48;
    ring = dist / 6;
    if (ring < 16) {
        y0 = g_MagicKnightsGrid->verts[ring][0].vy;
        y1 = g_MagicKnightsGrid->verts[ring + 1][0].vy;
        return y0 + (((y1 - y0) * (((dist - ring * 6) << 12) / 6)) >> 12);
    }
    return 0;
}
