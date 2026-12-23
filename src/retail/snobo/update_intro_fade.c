//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"

typedef struct {
    s32 timer;
} SnowFadeState;

extern SnowFadeState g_SnowFade;
extern s32 g_SnowOt;
extern void (*g_SnowMainFunc)(void);

extern void SnowDrawColorFade(u32, s32);
extern void SnowMainNext(void);

void SnowUpdateIntroFade(void) {
    u8 c;

    g_SnowFade.timer += 4;
    c = g_SnowFade.timer;
    SnowDrawColorFade((c << 16) | (c << 8) | c, g_SnowOt);
    if (g_SnowFade.timer >= 0xFC) {
        g_SnowFade.timer = 0;
        g_SnowMainFunc = SnowMainNext;
    }
}
