//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "common.h"

extern u8 g_FieldMemoryBank1[256];
extern u8 g_FieldMemoryBank2[256]; // follows the first bank

void ClearFieldMemory(void) {
    u8* p;
    s32 i;

    i = LEN(g_FieldMemoryBank1) + LEN(g_FieldMemoryBank2) - 1;
    p = &g_FieldMemoryBank1[i];
    for (; i >= 0; i--) {
        *p-- = 0;
    }
}
