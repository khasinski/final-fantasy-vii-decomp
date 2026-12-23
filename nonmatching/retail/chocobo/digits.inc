#include "../../../src/retail/chocobo/chocobo_retail.h"

void ChocoboDrawBetNumber(u32 number, s32 x, s32 y) {
    SPRT_16 digits[11];
    s32 i;
    s32 digit;

    g_ChocoboDigitPage.tpage = GetTPage(0, 0, 640, 256);
    *(POLY_FT3*)&g_ChocoboCurBuf->prims[g_ChocoboPrimCount] = g_ChocoboDigitPage;
    addPrim(&g_ChocoboCurBuf->ot[61], &g_ChocoboCurBuf->prims[g_ChocoboPrimCount]);
    g_ChocoboPrimCount++;

    if (!number) {
        digits[0].x0 = x;
        digits[0].y0 = y;
        digits[0].u0 = 8;
        digits[0].v0 = 240;
        digits[0].clut = 0x79E4;
        setlen(&digits[0], 3);
        *(u32*)&digits[0].r0 = 0x7C808080;
        *(SPRT_16*)&g_ChocoboCurBuf->prims[g_ChocoboPrimCount] = digits[0];
        addPrim(&g_ChocoboCurBuf->ot[60], &g_ChocoboCurBuf->prims[g_ChocoboPrimCount]);
        g_ChocoboPrimCount++;
    } else {
        for (i = 0; i < LEN(digits); i++) {
            digit = number % 10;
            digits[i].x0 = x - i * 12;
            digits[i].y0 = y;
            if (number) {
                digits[i].u0 = digit * 16 + 8;
            } else {
                digits[i].u0 = 240;
            }
            digits[i].v0 = 240;
            digits[i].clut = 0x79E4;
            setlen(&digits[i], 3);
            *(u32*)&digits[i].r0 = 0x7C808080;
            number /= 10;
            *(SPRT_16*)&g_ChocoboCurBuf->prims[g_ChocoboPrimCount] = digits[i];
            addPrim(&g_ChocoboCurBuf->ot[60], &g_ChocoboCurBuf->prims[g_ChocoboPrimCount]);
            g_ChocoboPrimCount++;
        }
    }
}
