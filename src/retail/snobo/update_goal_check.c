//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"
#include "region.h"

typedef union {
    u8 b;
    s16 h;
} SnowPlayerState;

extern u32 g_SnowPadA;
extern u32 g_SnowPadB;
extern s16 g_SnowCourseId;
extern s16 g_SnowCurSec;
extern s16 g_SnowCourseGoalSec[];
extern s16 g_SnowGoalTimer;
extern SnowPlayerState g_SnowPlayerState;
extern u8 g_SnowGoalReady;
extern s32 g_SnowFinishFade;
extern s32 g_SnowFinishTimer;
#ifdef SNOW_PAL
extern u8 g_SnowFinishDone;
#endif
extern void (*g_SnowMainFunc)(void);

extern void SnowStepRun(s32, s32);
extern void SnowUpdateFinishState(void);

void SnowUpdateGoalCheck(void) {
    g_SnowPadA = 0;
    g_SnowPadB = 0;
    SnowStepRun(1, 1);
    if (g_SnowCurSec == g_SnowCourseGoalSec[g_SnowCourseId]) {
        if (g_SnowGoalTimer >= 0x3C) {
            switch (g_SnowPlayerState.b) {
                case 1:
                case 0x11:
                case 0x12:
                    g_SnowPlayerState.h = 3;
                    break;
            }
        }
        if (g_SnowGoalReady != 0) {
            g_SnowFinishFade = 0;
            g_SnowFinishTimer = 0;
#ifdef SNOW_PAL
            g_SnowFinishDone = 0;
#endif
            g_SnowMainFunc = SnowUpdateFinishState;
        }
    }
}
