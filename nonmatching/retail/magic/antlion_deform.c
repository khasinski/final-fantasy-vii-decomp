//! PSYQ=3.3 CC1=2.6.3
#include "antlion.h"

s32 MagicEaseCamera(s32 t, s32 weight);

static inline s32 MagicLerp(s32 from, s32 to, s32 t) { return from + (((to - from) * t) >> 12); }

// Lowers the rings of the pit, the inner ones the most, and shades them from one grey to the other.
void MagicDeformPitMesh(s32 depth, s32 outer, s32 inner) {
    s32 scale = (depth << 12) / 1000;
    s32 i;
    s32 j;

    for (i = 0; i < 16; i++) {
        s32 full = 0x1000;
        s32 ease = MagicEaseCamera((i << 12) / 15, -0x3FF);
        s32 height;
        s32 grey;
        s32 color;

        height = (depth * (full - ease)) >> 12;
        for (j = 0; j < 16; j++) {
            g_MagicPitMesh->verts[i][j].vy = height;
        }
        grey = MagicLerp(outer, inner, (scale * ease) >> 12);
        *(u32*)&g_MagicPitMesh->colors[i] = grey | (color = grey << 8 | 0x3C000000) | grey << 16;
    }
}
