//! PSYQ=3.3 CC1=2.6.3
#include "laser2.h"

Laser2Trail* MagicAllocLaserTrail(void) {
    s16 i;

    for (i = 0; i < 500; i++) {
        if (g_MagicTrails[i].active == 0) {
            g_MagicTrails[i].active = 1;
            g_MagicTrails[i].frame = 0;
            return &g_MagicTrails[i];
        }
    }
    return NULL;
}
