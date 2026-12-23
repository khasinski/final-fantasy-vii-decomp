//! PSYQ=3.3 CC1=2.6.3
#include "nanntoka.h"

void MagicClearStars(void) {
    s32 i;

    for (i = 0; i < STAR_ROOM; i++) {
        g_MagicStars[i].frame = 0;
    }
}
