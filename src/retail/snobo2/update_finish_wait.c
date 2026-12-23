//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>
#include "../snobo/region.h"

// Four seconds.
#ifdef SNOW_PAL
#define SNOW_FINISH_FRAMES 200
#else
#define SNOW_FINISH_FRAMES 240
#endif

extern s32 g_Snow2FinishMode;
extern s32 g_Snow2BannerTimer;
extern s32 g_Snow2Unk53B0;
extern s32 g_Snow2Unk53A0;
extern s32 g_Snow2FinishTimer;
extern s16 g_Snow2FinishFlag;
extern s32 g_Snow2FinishArg;
extern void (*g_Snow2MainState)(void);

void Snow2DrawBannerB(s32 timer);
void Snow2RunFrameReplay(void);
s32 Snow2PrepareFinishA(void);
void Snow2PrepareFinishB(void);
void Snow2UpdateResultCount(void);
void Snow2UpdateFinishFade(void);

void Snow2UpdateFinishWait(void) {
    if (g_Snow2FinishMode != 0) {
        Snow2DrawBannerB(g_Snow2BannerTimer++);
    }

    g_Snow2Unk53B0 = 0;
    g_Snow2Unk53A0 = 0;
    Snow2RunFrameReplay();

    if (g_Snow2FinishTimer++ > SNOW_FINISH_FRAMES) {
        g_Snow2FinishTimer = 0;
        if (g_Snow2FinishFlag != 0) {
            g_Snow2FinishArg = Snow2PrepareFinishA();
        } else {
            Snow2PrepareFinishB();
        }
        g_Snow2MainState = (g_Snow2FinishFlag != 0) ? Snow2UpdateFinishFade : Snow2UpdateResultCount;
    }
}
