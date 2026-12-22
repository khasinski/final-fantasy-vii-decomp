//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "common.h"

extern u8 g_FieldMemoryBank1[2 * 256]; // the second bank follows the first

void ClearFieldMemory(void) {
    u8* p;
    s32 i;

    i = LEN(g_FieldMemoryBank1) - 1;
    p = &g_FieldMemoryBank1[i];
    for (; i >= 0; i--) {
        *p-- = 0;
    }
}
