//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include <game.h>
#include <akao.h>
#include "snow.h"
#include "tmd.h"
#include <libgpu.h>

extern RECT g_SnowScreens; // both frame buffers
extern u8 g_SnowRunning;   // cleared to leave the minigame
extern u32 g_SnowSavedSp;
extern s32 g_SnowFrameIdx;
extern s16 g_SnowSegYaw;
extern u16 g_SnowFrameCounter;
extern s32 g_SnowFade;
extern void (*g_SnowMainFunc)(void);

void SnowLoadSounds(void);
void SnowLoadTextures(void);
void SnowLoadModels(void);
void SnowStartRun(s32 courseId, s32 segment, s32 state);
void SnowResetScript(void);
void SnowInitHud(void);
void SnowReadPad(void);
void SnowSwapDrawBuffers(void);
void SnowSwapBuffers(void);
void SnowUpdateIntroFade(void);
void SnowInitSound(void);
void SnowSaveCourseLocation(void);
u32 SetSp(u32 sp);
void* SnowDrawTmdQueue(SnowTmdHeader* tmdData, u_long* ot, void* primBuf);

// Entry of the module: the ride down the mountain in the story.
void MINI_Snobo(void) {
    g_AkaoCmd.opcode = AKAO_SET_ALL_PAN;
    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
    AkaoExec();
    g_AkaoCmd.opcode = AKAO_SET_ALL_VOL_BALANCE;
    g_AkaoCmd.params[0] = AKAO_VOL_MAX;
    AkaoExec();
    g_AkaoCmd.opcode = AKAO_SET_ALL_PITCH;
    g_AkaoCmd.params[0] = 0;
    AkaoExec();
    SnowLoadSounds();
    SnowLoadTextures();
    SnowLoadModels();
    SetGeomOffset(0, 0);
    SetGeomScreen(0xA0);
    SnowStartRun(0, 0, 0x10);
    SnowResetScript();
    SnowInitHud();
    g_SnowFrameIdx = 0;
    g_SnowRunning = 1;
    ClearImage(&g_SnowScreens, 0, 0, 0);
    DrawSync(0);
    SetDispMask(1);
    g_SnowTrackYaw = 0;
    g_SnowSegYaw = 0;
    g_SnowFade = 0;
    g_SnowMainFunc = SnowUpdateIntroFade;
    while (g_SnowRunning) {
        SnowReadPad();
        SnowSwapDrawBuffers();
        g_SnowMainFunc();
        g_SnowSavedSp = SetSp(0x1F8003FC);
        g_SnowPrim = SnowDrawTmdQueue((SnowTmdHeader*)SNOW_MODEL_BUFFER, g_SnowOt, g_SnowPrim);
        SetSp(g_SnowSavedSp);
        SnowSwapBuffers();
        SystemCdromReadChain();
        g_SnowFrameCounter++;
    }
    SetDispMask(1);
    SnowInitSound();
    SnowSaveCourseLocation();
}
