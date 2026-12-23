//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

typedef struct {
    /* 0x00 */ u32 bestTime;
    /* 0x04 */ u32 pad04[3];
} Snow2CourseRecord;

typedef struct {
    /* 0x00 */ s32 timer;
} Snow2FadeState;

extern Snow2FadeState g_Snow2Fade;
extern s32 g_Snow2FadeColor;
extern s32 g_Snow2Unk53B0;
extern s32 g_Snow2Unk53A0;
extern s16 g_Snow2FrameMode;
extern u8 g_Snow2GhostEnabled;
extern s16 g_Snow2FinishFlag;
extern s16 g_Snow2GhostCount;
extern s16 g_Snow2CourseIdx;
extern u32 g_Snow2RunTimer;
extern Snow2CourseRecord g_Snow2Records[];
extern void (*g_Snow2MainState)(void);

void Snow2StartFadeOut(void);
void Snow2DrawFade(s32 alpha, s32 color);
void Snow2RunFrameActive(void);
void Snow2SaveGhost(void);
void Snow2DrawSolidFade(s32 alpha, s32 color);
void Snow2StateEnd(void);

void Snow2UpdateEndTransition(void) {
    if (g_Snow2Fade.timer == 0) {
        Snow2StartFadeOut();
    }

    g_Snow2Fade.timer += 8;
    if (g_Snow2Fade.timer < 0x100) {
        Snow2DrawFade(g_Snow2Fade.timer, g_Snow2FadeColor);
        g_Snow2Unk53B0 = 0;
        g_Snow2Unk53A0 = 0;
        g_Snow2FrameMode = 0;
        Snow2RunFrameActive();
    } else {
        if (g_Snow2GhostEnabled != 0 &&
            g_Snow2FinishFlag != 0 &&
            g_Snow2GhostCount < 0x1BB0 &&
            g_Snow2RunTimer < g_Snow2Records[g_Snow2CourseIdx].bestTime) {
            Snow2SaveGhost();
        }
        Snow2DrawSolidFade(0x00FFFFFF, g_Snow2FadeColor);
        g_Snow2MainState = Snow2StateEnd;
    }
}
