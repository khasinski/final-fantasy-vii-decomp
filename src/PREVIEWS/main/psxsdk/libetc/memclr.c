//! PSYQ=3.3 CC1=2.7.2
#include "common.h"

// libetc interrupt setup: clears n words.
void VSync_memclr(s32* p, s32 n) {
    s32 unused[2];
    s32 i = n - 1;

    if (n != 0) {
        do {
            *p++ = 0;
        } while (--i != -1);
    }
}
