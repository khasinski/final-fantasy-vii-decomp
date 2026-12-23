//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"

// Frees all 300 particle slots.
void MagicResetSubFuncs300(void) {
    s32 i;

    for (i = 0; i < 300; i++) {
        g_MagicSubFuncs300[i] = NULL;
    }
}
