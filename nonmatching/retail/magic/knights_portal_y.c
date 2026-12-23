//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

s32 MagicSamplePortalY(s32 dist) {
    s32 d = dist / 48;
    s32 idx = d / 6;
    s32 frac;
    s32 y0;
    s32 y1;

    if (idx < 16) {
        frac = ((d - idx * 6) << 12) / 6;
        y0 = g_MagicPortalMesh->verts[idx][0].vy;
        y1 = g_MagicPortalMesh->verts[idx + 1][0].vy;
        return y0 + (((y1 - y0) * frac) >> 12);
    }
    return 0;
}
