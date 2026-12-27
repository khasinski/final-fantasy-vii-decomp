//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "field/field_private.h"

// Bank 2 follows bank 1 in globals.c. The loop clears both in one backward pass.
void ClearFieldMemory(void) {
    u8* p;
    s32 i;

    i = LEN(g_FieldMemoryBank1) + LEN(g_FieldMemoryBank2) - 1;
    p = &g_FieldMemoryBank1[i];
    for (; i >= 0; i--) {
        *p-- = 0;
    }
}
