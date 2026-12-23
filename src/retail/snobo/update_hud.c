//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"
#include "region.h"
#include "run_time.h"

#ifdef SNOW_PAL
#define SNOW_SPEED_X 0x58
#else
#define SNOW_SPEED_X 0x5C
#endif

extern s16 g_SnowHudActive;
extern u8 g_SnowTimerRunning;
extern u16 g_SnowFrameCount;
extern s16 g_SnowPlayerSpeed;
extern u16 g_SnowSpeedDisplay;
extern s16 g_SnowShowBalloons;

#ifdef SNOW_PAL
// The last argument is the length of a frame.
extern SnowTime SnowTickTimer(SnowTime, s32);
#else
extern SnowTime SnowTickTimer(SnowTime);
#endif
extern u16 SnowEvalMaskTable(u16);
extern void SnowDrawTimer(SnowTime, s32, s32);
extern void SnowDrawSpeed(u16, s32, s32);
extern void SnowDrawBalloons(void);

void SnowUpdateHud(void) {
#ifdef SNOW_PAL
    if (g_SnowHudActive != 0 && g_SnowTimerRunning != 0) {
        g_SnowRunTime = SnowTickTimer(g_SnowRunTime, 0x200);
#else
    if (g_SnowHudActive != 0) {
        if (g_SnowTimerRunning != 0) {
            g_SnowRunTime = SnowTickTimer(g_SnowRunTime);
        }
#endif
        if (g_SnowFrameCount & 1) {
            g_SnowSpeedDisplay = SnowEvalMaskTable((g_SnowPlayerSpeed * 150) / 2048);
        }
    }
    SnowDrawTimer(g_SnowRunTime, -0x98, -0x60);
    SnowDrawSpeed(g_SnowSpeedDisplay, SNOW_SPEED_X, -0x60);
    if (g_SnowShowBalloons != 0) {
        SnowDrawBalloons();
    }
}
