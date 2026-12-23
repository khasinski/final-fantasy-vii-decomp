//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

s32 MagicEaseZero(s32 t, s32 weight);

void MagicUpdatePortalHeight(s32 height, s32 colorStart, s32 colorEnd) {
    s32 scale = (height << 12) / 2500;
    s32 i;
    s32 j;
    s32 e;
    s32 y;
    s32 c;

    for (i = 0; i < 16; i++) {
        e = MagicEaseZero((i << 12) / 15, -0x3FF);
        y = (height * (0x1000 - e)) >> 12;
        for (j = 0; j < 32; j++) {
            g_MagicPortalMesh->verts[i][j].vy = y;
        }
        c = colorStart + (((colorEnd - colorStart) * ((scale * e) >> 12)) >> 12);
        g_MagicPortalMesh->colors[i] = 0x3C000000 | (c << 16) | (c << 8) | c;
    }
}
