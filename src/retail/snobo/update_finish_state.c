//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"

typedef struct {
    s32 speed;
} SnowSpeedState;

typedef struct {
    s32 timer;
} SnowFinishState;

extern SnowSpeedState g_SnowSpeedState;
extern u8 g_SnowPlayerState;
extern u32 g_SnowPadA;
extern u32 g_SnowPadB;
extern SnowFinishState g_SnowFinish;
extern s32 g_SnowFinishFade;
extern s32 g_SnowFadeColor;
extern void (*g_SnowMainFunc)(void);

extern void SnowStepRun(s32, s32);
extern void SnowDrawFade(s32, s32);
extern void SnowEndResult(void);

void SnowUpdateFinishState(void) {
    g_SnowSpeedState.speed -= 0xC00;
    if (g_SnowPlayerState >= 3 && g_SnowPlayerState <= 6) {
        g_SnowPadA = 0;
        g_SnowPadB |= 0x40;
    } else {
        g_SnowPadA = 0;
        g_SnowPadB = 0;
    }
    SnowStepRun(1, 1);
    if (++g_SnowFinish.timer >= 0x3D) {
        g_SnowFinishFade += 2;
        SnowDrawFade(g_SnowFinishFade, g_SnowFadeColor);
        if (g_SnowFinishFade >= 0xFC) {
            g_SnowMainFunc = SnowEndResult;
        }
    }
}
