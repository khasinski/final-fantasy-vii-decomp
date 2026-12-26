//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "system.h"
#include <libetc.h>

extern u_long g_SnowOtBuffers[2][SNOW_OT_SIZE];
extern u8 g_SnowPrimBuffers[2][0xD000];
extern s16 g_SnowPrimCount; // only cleared

void SnowSwapDrawBuffers(void) {
    g_SnowFrameIdx ^= 1;
    g_SnowOt = g_SnowOtBuffers[g_SnowFrameIdx];
    ClearOTagR(g_SnowOt, SNOW_OT_SIZE);
    g_SnowPrim = g_SnowPrimBuffers[g_SnowFrameIdx];
}

void SnowSwapBuffers(void) {
    DrawSync(0);
    VSync(g_SnowPaused ? 2 : 0);
    PutDrawEnv(&g_SnowDrawEnv[g_SnowFrameIdx]);
    PutDispEnv(&g_SnowDispEnv[g_SnowFrameIdx]);
    DrawOTag(&g_SnowOtBuffers[g_SnowFrameIdx][SNOW_OT_SIZE - 1]);
    g_SnowPrimCount = 0;
}
