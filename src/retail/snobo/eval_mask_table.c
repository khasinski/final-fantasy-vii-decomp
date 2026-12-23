//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

extern u16 g_SnowBitTable[];

u16 SnowCombineMask(u16 a, u16 b);

u16 SnowEvalMaskTable(u16 mask) {
    u16 res;
    u16* tbl;

    res = 0;
    tbl = g_SnowBitTable;
    while (mask != 0) {
        if (mask & 1) {
            res = SnowCombineMask(res, *tbl);
        }
        mask >>= 1;
        tbl++;
    }
    return res;
}
