//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

#define SUB_SINE(angle) ((s16*)g_SubSinCos)[2 * (angle)]

// Moves the picture along two sines whose size goes down after a hit.
void SubUpdateShake(void) {
    s32 sine;

    if (g_SubShake.request) {
        if (g_SubShake.size == 0) {
            g_SubShake.angleX = g_SubShake.startX;
            g_SubShake.angleY = g_SubShake.startY;
        }
        g_SubShake.request = 0;
        g_SubShake.size = g_SubShake.startSize;
    } else {
        g_SubShake.angleX = (g_SubShake.angleX + g_SubShake.speedX) & 0xFFF;
        g_SubShake.angleY = (g_SubShake.angleY + g_SubShake.speedY) & 0xFFF;
    }
    sine = SUB_SINE(g_SubShake.angleX);
    g_SubShake.x = g_SubShake.size * sine / 4096 >> 8;
    sine = SUB_SINE(g_SubShake.angleY);
    g_SubShake.y = g_SubShake.size * sine / 4096 >> 8;
    g_SubShake.size += g_SubShake.growth;
    if (g_SubShake.size < 0) {
        g_SubShake.size = 0;
    }
}
