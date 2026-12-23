#include "chocobo_retail.h"

#define NEXT_PRIM g_ChocoboCurBuf->prims[g_ChocoboPrimCount]

void ChocoboDrawPrizes(void) {
    s32 i;

    ChocoboDrawText(g_ChocoboPrizeNames[g_ChocoboPrizeIndices[0]], CHOCOBO_PRIZE_NAME_LEN, 0x25, 0xAC);
    ChocoboDrawText(g_ChocoboPrizeNames[g_ChocoboPrizeIndices[1]], CHOCOBO_PRIZE_NAME_LEN, 0x25, 0xC0);
    ChocoboDrawText(g_ChocoboPrizeNames[g_ChocoboPrizeIndices[2]], CHOCOBO_PRIZE_NAME_LEN, 0x25, 0xD4);
    for (i = 0; i < 3; i++) {
        NEXT_PRIM.ft4.x0 = NEXT_PRIM.ft4.x2 = 15;
        NEXT_PRIM.ft4.y0 = NEXT_PRIM.ft4.y1 = i * 21 + 0xA9;
        NEXT_PRIM.ft4.x1 = NEXT_PRIM.ft4.x3 = 15 + 16;
        NEXT_PRIM.ft4.y2 = NEXT_PRIM.ft4.y3 = i * 21 + 0xA9 + 16;
        NEXT_PRIM.ft4.tpage = GetTPage(0, 0, 640, 256);
        NEXT_PRIM.ft4.clut = 0x7A64;
        NEXT_PRIM.ft4.u0 = NEXT_PRIM.ft4.u2 = 0xD8;
        NEXT_PRIM.ft4.u1 = NEXT_PRIM.ft4.u3 = 0xD8 + 16;
        NEXT_PRIM.ft4.v0 = NEXT_PRIM.ft4.v1 = i * 34 + 0x98;
        NEXT_PRIM.ft4.v2 = NEXT_PRIM.ft4.v3 = i * 34 + 0x98 + 16;
        *(u32*)&NEXT_PRIM.ft4.r0 = 0x2E808080;
        setlen(&NEXT_PRIM.ft4, 9);
        addPrim(&g_ChocoboCurBuf->ot[2], &NEXT_PRIM);
        g_ChocoboPrimCount++;
    }
}
