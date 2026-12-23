//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define STAR_COUNT 100
#ifdef RETAIL_JP
#define STAR_TOP 2500
#else
#define STAR_TOP 1500
#endif

typedef struct {
    s16 active;
    s16 frame;
    SVECTOR pos;
    s16 speed; // like the next, only set by the Japanese version
    s16 lifetime;
    s16 pad10[2];
} MagicStar;

extern MagicStar g_MagicStars[STAR_COUNT];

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
            g_MagicStars[i].speed = 0;
            g_MagicStars[i].lifetime = 20;
#endif
            return;
        }
    }
}
