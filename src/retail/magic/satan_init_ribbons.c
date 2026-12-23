//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"

void MagicInitSatanRibbons(void) {
    s32 i;

    g_MagicRibbonCount = 0;
    for (i = 0; i < 8; i++) {
        g_MagicRibbons[i].flags = 0;
    }
}
