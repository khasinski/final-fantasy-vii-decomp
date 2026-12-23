//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>
#include <libgpu.h>
#include <libetc.h>

extern s16 g_SnowDoubleVSync;
extern s32 g_SnowFrameIdx;
extern DRAWENV g_SnowDrawEnv[2];
extern DISPENV g_SnowDispEnv[2];
extern u_long g_SnowOT[2][4096];
extern s16 g_SnowPrimCount;

void SnowSwapBuffers(void) {
    DrawSync(0);
    VSync(g_SnowDoubleVSync ? 2 : 0);
    PutDrawEnv(&g_SnowDrawEnv[g_SnowFrameIdx]);
    PutDispEnv(&g_SnowDispEnv[g_SnowFrameIdx]);
    DrawOTag(g_SnowOT[g_SnowFrameIdx]);
    g_SnowPrimCount = 0;
}
