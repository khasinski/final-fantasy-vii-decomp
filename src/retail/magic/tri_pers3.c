//! PSYQ=3.3 CC1=2.6.3
#include "tri_pers3.h"

POLY_G3* MagicProjectTriG3(void) {
    POLY_G3* prim = g_BattlePrim;
    s32 p;
    s32 flag;

    RotTransPers3(&g_MagicTriVerts[0], &g_MagicTriVerts[1], &g_MagicTriVerts[2], (long*)&prim->x0, (long*)&prim->x1,
                  (long*)&prim->x2, &p, &flag);
    *(u32*)prim = 0x06000000;
    g_BattlePrim = prim + 1;
    return prim;
}
