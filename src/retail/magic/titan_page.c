//! PSYQ=3.3 CC1=2.6.3
#include "titan.h"

// Shows a page of the video memory in the upper left corner of the screen. No part of the effect starts it.
void MagicDrawPage(void) {
    POLY_FT4* prim = g_BattlePrim;
    MagicSpriteEffect* effect = CURRENT_EFFECT;

    SetPolyFT4(prim);
    setRGB0(prim, 0x80, 0x80, 0x80);
    setXY4(prim, 0, 0, 0x60, 0, 0, 0x80, 0x60, 0x80);
    setUV4(prim, 0, 0, 0xC0, 0, 0, 0xFF, 0xC0, 0xFF);
    prim->tpage = 0x10C;
    AddPrim(&g_cDb->ot[4101], prim);
    g_BattlePrim = prim + 1;
    effect->frame++;
}
