//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern void* g_BattlePrim;

// Covers the left part of the screen with the picture of the ground.
void MagicDrawPage(void) {
    POLY_FT4* poly = g_BattlePrim;

    SetPolyFT4(poly);
    setRGB0(poly, 0x80, 0x80, 0x80);
    setXYWH(poly, 0, 0, 0x60, 0x80);
    setUVWH(poly, 0, 0, 0xC0, 0xFF);
    poly->tpage = 0x10D;
    AddPrim(&g_cDb->otFront[1], poly);
    g_BattlePrim = poly + 1;
}
