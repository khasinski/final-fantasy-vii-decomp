//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct NanntokaCopyPrim {
    u_long tag;
    u8 pad0[3];
    u8 code;
    u_long cmd;
    s16 sx;
    s16 sy;
    s16 dx;
    s16 dy;
    s16 w;
    s16 h;
} NanntokaCopyPrim;

void MagicNanntokaCopyScreen(s32 otz) {
    NanntokaCopyPrim* prim = (NanntokaCopyPrim*)g_MagicPrimBuffer;
    s16 dispX;
    s16 dispY;

    setlen(&prim[0], 5);
    prim[0].code = 1;
    setlen(&prim[1], 5);
    prim[1].code = 1;
    setlen(&prim[2], 5);
    prim[2].code = 1;
    setlen(&prim[3], 5);
    prim[3].code = 1;

    prim[0].cmd = 0x80000000;
    prim[1].cmd = 0x80000000;
    prim[2].cmd = 0x80000000;
    prim[3].cmd = 0x80000000;

    dispX = g_cDb->disp.disp.x;
    prim[0].sx = dispX;
    prim[1].sx = prim[2].sx = prim[3].sx = dispX + 240;

    dispY = g_cDb->disp.disp.y;
    prim[0].w = 240;
    prim[1].w = prim[2].w = prim[3].w = 80;
    prim[1].sy = dispY;
    prim[0].h = 168;
    prim[1].h = prim[2].h = prim[3].h = 56;
    prim[0].sy = dispY;
    {
        s16 baseY = prim[1].sy;
        prim[2].sy = baseY + 56;
        prim[3].sy = baseY + 112;
    }

    prim[1].dx = 0x300;
    prim[0].dx = 0x300;
    prim[2].dx = 0x350;
    prim[3].dx = 0x3A0;
    prim[1].dy = prim[2].dy = prim[3].dy = 168;
    prim[0].dy = 0;

    addPrim(&g_cDb->ot[otz], &prim[0]);
    addPrim(&g_cDb->ot[otz], &prim[1]);
    addPrim(&g_cDb->ot[otz], &prim[2]);
    addPrim(&g_cDb->ot[otz], &prim[3]);
    g_MagicPrimBuffer = &prim[4];
}
