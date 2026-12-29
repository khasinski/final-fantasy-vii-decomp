//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "monster.h"

extern char g_MonsterPageNumber[];

// Print the one-based page number and the fixed total for this list.
void GuideFormatPageNumber(s32 page, s32 kind) {
    s32 places[] = {10, 1};
    s32 i;
    s32 digit;
    // The original reloads the place value after each successful subtraction.
    const volatile s32* place;
    s32 value;
    char* out;
    s32 zero;

    i = 0;
    page++;
    zero = '0';
    out = g_MonsterPageNumber;
    place = places;
    do {
        value = *place;
        page -= value;
        digit = 0;
        if (page < 0) {
            *out = zero;
        } else {
            for (;;) {
                page -= value;
                digit++;
                if (page < 0) {
                    break;
                }
                value = *place;
            }
            value = digit + '0';
            *out = value;
        }
        page += *place;
        out++;
        i++;
        place++;
    } while (i < 2);
    g_MonsterPageNumber[i++] = '/';
    switch (kind) {
    case 0:
        g_MonsterPageNumber[i++] = '0';
        g_MonsterPageNumber[i++] = '3';
        break;
    case 1:
        g_MonsterPageNumber[i++] = '0';
        g_MonsterPageNumber[i++] = '5';
        break;
    case 2:
        g_MonsterPageNumber[i++] = '1';
        g_MonsterPageNumber[i++] = '5';
        break;
    case 3:
        g_MonsterPageNumber[i++] = '0';
        g_MonsterPageNumber[i++] = '4';
        break;
    case 4:
        g_MonsterPageNumber[i++] = '0';
        g_MonsterPageNumber[i++] = '2';
        break;
    }
    g_MonsterPageNumber[i] = 0;
}
