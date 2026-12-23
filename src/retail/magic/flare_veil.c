//! PSYQ=3.3 CC1=2.6.3
#include "flare_spell.h"

// Covers the stage behind the fighters with one color.
void MagicDrawVeil(u8 r, u8 g, u8 b) {
    POLY_F4* poly = g_MagicPrimBuffer;
    s32 count = 30;
    s32 left = 0;
    s32 right = 319;
    s32 height = 6 << 16;
    s32 color = r | (g << 8) | (b << 16);
    s32 i;

    for (i = 0; i < count; i++) {
        *(s32*)&poly->x2 = left;
        left += height;
        *(s32*)&poly->x3 = right;
        right += height;
        *(s32*)&poly->x0 = left;
        *(s32*)&poly->x1 = right;
        *(s32*)&poly->r0 = color;
        setPolyF4(poly);
        addPrim(&g_cDb->ot[0xFFF], poly);
        poly++;
    }
    g_MagicPrimBuffer = poly;
}
