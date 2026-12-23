//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"

void MagicInitSatanSpirits(void) {
    s32 i;

    g_MagicSpiritCount = 0;
    for (i = 0; i < SATAN_SPIRITS; i++) {
        g_MagicSpirits[i].flags = 0;
    }
}
