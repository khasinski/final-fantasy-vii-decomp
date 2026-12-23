#include "chocobo_retail.h"

void ChocoboDrawPrizes(void) {
    s32 i;

    ChocoboDrawText(g_ChocoboPrizeNames[g_ChocoboPrizeIndices[0]], CHOCOBO_PRIZE_NAME_LEN, 0x25, 0xAC);
    ChocoboDrawText(g_ChocoboPrizeNames[g_ChocoboPrizeIndices[1]], CHOCOBO_PRIZE_NAME_LEN, 0x25, 0xC0);
    ChocoboDrawText(g_ChocoboPrizeNames[g_ChocoboPrizeIndices[2]], CHOCOBO_PRIZE_NAME_LEN, 0x25, 0xD4);
    for (i = 0; i < 3; i++) {
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.x0 = g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.x2 = 15;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.y0 = g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.y1 = i * 21 + 0xA9;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.x1 = g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.x3 = 15 + 16;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.y2 = g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.y3 = i * 21 + 0xA9 + 16;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.tpage = GetTPage(0, 0, 640, 256);
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.clut = 0x7A64;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.u0 = g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.u2 = 0xD8;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.u1 = g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.u3 = 0xD8 + 16;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.v0 = g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.v1 = i * 34 + 0x98;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.v2 = g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.v3 = i * 34 + 0x98 + 16;
        *(u32*)&g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft4.r0 = 0x2E808080;
        setlen(&g_ChocoboCurBuf->prims[g_ChocoboPrimCount], 9);
        addPrim(&g_ChocoboCurBuf->ot[2], &g_ChocoboCurBuf->prims[g_ChocoboPrimCount]);
        g_ChocoboPrimCount++;
    }
}
