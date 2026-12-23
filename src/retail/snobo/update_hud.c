//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"

extern s16 g_SnowHudActive;
extern u8 g_SnowTimerRunning;
extern u32 g_SnowRunTime;
extern u16 g_SnowFrameCount;
extern s16 g_SnowPlayerSpeed;
extern u16 g_SnowSpeedDisplay;
extern s16 g_SnowShowBalloons;

extern void SnowTickTimer(u32*, u32);
extern u16 SnowEvalMaskTable(u16);
extern void SnowDrawTimer(u32, s32, s32);
extern void SnowDrawSpeed(u16, s32, s32);
extern void SnowDrawBalloons(void);

void SnowUpdateHud(void) {
    u32 tmp;

    if (g_SnowHudActive != 0) {
        if (g_SnowTimerRunning != 0) {
            SnowTickTimer(&tmp, g_SnowRunTime);
            g_SnowRunTime = tmp;
        }
        if (g_SnowFrameCount & 1) {
            g_SnowSpeedDisplay = SnowEvalMaskTable((g_SnowPlayerSpeed * 150) / 2048);
        }
    }
    SnowDrawTimer(g_SnowRunTime, -0x98, -0x60);
    SnowDrawSpeed(g_SnowSpeedDisplay, 0x5C, -0x60);
    if (g_SnowShowBalloons != 0) {
        SnowDrawBalloons();
    }
}
