//! PSYQ=3.3 CC1=2.6.3
#include "lasboss2.h"

#ifdef RETAIL_JP
#define STAR_TOP 2500
#else
#define STAR_TOP 1500
#endif

void MagicAddStar(void) {
    s16 i;

    for (i = 0; i < STAR_COUNT; i++) {
        if (g_MagicStars[i].active == 0) {
            rand();
            g_MagicStars[i].active = 1;
            g_MagicStars[i].frame = 0;
            g_MagicStars[i].pos.vx = rand() % 3000 - 1500;
            g_MagicStars[i].pos.vy = rand() % 3000 - STAR_TOP;
            g_MagicStars[i].pos.vz = 12000;
#ifdef RETAIL_JP
            g_MagicStars[i].velocityX = 0;
            g_MagicStars[i].velocityY = 20;
#endif
            return;
        }
    }
}
