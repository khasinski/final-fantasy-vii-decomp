//! PSYQ=3.3
#include "condor.h"

// The name of a kind of soldier and the number of this one.
void CondorUploadName(s16 type, s16 index) {
    u8 digits[2];
    s32 row;
    s32 col;
    s32 out;
    s32 text;
    s32 src;

    out = 0;
    if (type == -1) {
        text = 14;
        for (row = 0; row < 16; row++) {
            for (col = 0; col < 11; col++) {
                g_CondorImage[out++] = *(u32*)(text * 2048 + row * 128 + col * 4 + (s32)CONDOR_TEXTS);
            }
        }
    } else {
        if (index == -1) {
            digits[0] = 11;
            digits[1] = 11;
        } else {
            g_CondorNumber = g_CondorUnits[index].serial;
            if (g_CondorSubMode == 7) {
                g_CondorNumber = g_CondorUnitSerials[type];
            }
            g_CondorDigitCount = 0;
            digits[0] = CondorNextDigit(10);
            digits[1] = CondorNextDigit(1);
            if (digits[0] == 0xFF) {
                digits[0] = 0;
            }
        }
        src = type / 6 * 8 + type % 6 * 512;
        for (row = 0; row < 16; row++) {
            for (col = 0; col < 8; col++) {
                g_CondorImage[out++] = *(u32*)(src * 4 + row * 128 + col * 4 + (s32)CONDOR_NAMES);
            }
            g_CondorImage[out++] = *(u32*)((s32)CONDOR_BIG_DIGITS + digits[0] * 4 + row * 128);
            g_CondorImage[out++] = *(u32*)((s32)CONDOR_BIG_DIGITS + digits[1] * 4 + row * 128);
            g_CondorImage[out++] = 0;
        }
    }
    g_CondorNameRect.x = 0x3AA;
    g_CondorNameRect.y = 3;
    g_CondorNameRect.w = 22;
    g_CondorNameRect.h = 16;
    LoadImage(&g_CondorNameRect, g_CondorImage);
    DrawSync(0);
}
