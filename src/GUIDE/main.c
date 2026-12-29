//! PSYQ=4.0 G=8 COMM=true
#include "window.h"
#include <libetc.h>

// The disc build still passes the development directory to GuideSetSource.
s16 g_Source = 2;
u8 g_FileOpen = 0;
char* g_RootPath = "E:\\WORK\\FF\\FFDATA\\";

u8 g_GuideMasterVolume = 100;
s16 g_GuideAudioState = -1;
s16 g_GuideVab = -1;
s16 g_GuideSequence = -1;

// GuideIndexFiles uses this order for the file handles passed to the page loaders.
char* g_Paths[] = {
    "\\FF_SYS.LPK;1",
    "\\FF_OPN.LPK;1",
    "\\FFANM.APK;1",
    "\\S1G\\TITLE.S1G;1",
    "\\S1G\\INST_M.S1G;1",
    "\\S1G\\INST_P.S1G;1",
    "\\NPK_MAIN.NPK;1",
    "\\NPK_WM.NPK;1",
    "\\NPK_DF.NPK;1",
    "\\NPK_MAKE.NPK;1",
    "\\NPK_DF2.NPK;1",
    "\\NPK_ACC.NPK;1",
    "\\NPK_BOU.NPK;1",
    "\\NPK_ETC.NPK;1",
    "\\NPK_MON.NPK;1",
    "\\NPK_WEP.NPK;1",
    "\\CG.FFD;1",
    "\\BG\\DATF001.LPK;1",
    "\\BG\\DATF002.LPK;1",
    "\\BG\\DATF003.LPK;1",
    "\\BG\\DATF004.LPK;1",
    "\\BG\\DATF005.LPK;1",
    "\\BG\\DATF006.LPK;1",
    "\\BG\\DATF007.LPK;1",
    "\\BG\\DATF008.LPK;1",
    "\\BG\\DATF009.LPK;1",
    "\\HERO\\HERO.FFD;1",
    "\\ITEM\\MATER\\MATER.FFD;1",
    "\\MAKINGCG\\MAKINGCG.NPK;1",
    "\\R3D\\RIDE_0.NPK;1",
    "\\SM\\SM000.FFD;1",
    "\\SM\\SM001.FFD;1",
    "\\TEXT\\MLIST.LPK;1",
    "\\TOWN\\FF_TTOWN.NPK;1",
    "\\STR\\PP07FFA.STR;1",
    "\\STR\\PP07FFB.STR;1",
    "\\STR\\PP07FFC.STR;1",
    "\\STR\\PP07FFD.STR;1",
    "\\STR\\PP07FFE.STR;1",
};

void GuideCloseIfOpen(void) {
    if (g_FileOpen == 1) {
        GuideCloseFile();
        GuideFinishRead();
    }
    g_FileOpen = 0;
}

void GuideNoOp(void) {}

void GuideInitServices(void) { GuideInitAudio(); }

extern GuideConfig g_Config;
extern GuidePage g_OpeningPage;
extern CdlFILE g_FileIndex[LEN(g_Paths)];
extern u8 g_RenderBuffer[];
extern u8 g_PageWork[];
extern u8 g_ImageBuffer[];
extern u8 g_TextTable[];
extern GuideWindow g_PrimaryWindow;
extern GuideWindow g_Window0;
extern GuideWindow g_Window1;
extern GuideWindow g_Window2;
extern GuideWindow g_Window3;
extern GuideWindow g_Window4;
extern u8 g_WipeBuffer[];
extern s32 g_Light[3];
extern u16 g_PreviousButtons1, g_PreviousButtons2;
extern u16 g_Input1, g_Input2;
extern u16 g_Pad1, g_Pad2;
extern s32 g_MaxDepth;
extern GuideCallback g_ReadBank;
extern char g_Signature[];

u8 g_DeferBodyRead;

void GuideInit(void) {
    // The original copies this unused 512 x 224 rectangle at y = 8 before selecting 512 x 240.
    u8 viewport[8] = {0, 0, 8, 0, 0, 2, 224, 0};

    ResetCallback();
    GuideInitGraphics(512, 240, 4, 0, 0);
    GuideInitBuffers();
    CdInit();
    GuideInitPad();
    GuideIndexFiles(g_Paths, g_FileIndex, LEN(g_Paths));
    GuideSetSource(g_Source, g_RootPath);
    g_PreviousButtons1 = g_PreviousButtons2 = 0;
    g_Pad1 = g_Pad2 = 0;
    g_Input1 = g_Input2 = 0;
    GuideInitRenderer(12, 0x21000, g_RenderBuffer, 0);
    GuideSetFont(960, 0, 20, 20, 200, 196, 2, 512);
    g_Light[2] = g_Light[1] = g_Light[0] = 2048;
    GuideSetAmbient(2048, 2048, 2048);
    // No extra fields are saved. The original passes the font table as an unused pointer.
    GuideSetResumeFields(0, (s32**)g_TextTable);
    GuideStart(GuideConfigure(&g_Config, &g_OpeningPage, GuideNoOp, NULL, g_PageWork, g_ImageBuffer, 0x25800,
                              GuideInitServices, g_Signature));
    g_MaxDepth = 4095;
    GuideSetProjection(1000);
    GuideInitWindow(&g_PrimaryWindow);
    GuideSetWindowCallback(&g_PrimaryWindow);
    GuideInitWindow(&g_Window0);
    GuideInitWindow(&g_Window1);
    GuideInitWindow(&g_Window2);
    GuideInitWindow(&g_Window3);
    GuideInitWindow(&g_Window4);
    GuideInitWipeBuffers(g_WipeBuffer);
    g_ReadBank = GuideReadPendingBank;
    g_DeferBodyRead = 0;
}

void GuideMain(void) {
    GuideRuntimeInit();
    GuideInit();
    GuideRun();
}

// The three UI sounds share a bank and a middle C at full volume.
void GuidePlayProgram10(void) { SsUtKeyOn(g_GuideVab, 10, 0, 60, 0, 127, 127); }
void GuidePlayProgram11(void) { SsUtKeyOn(g_GuideVab, 11, 0, 60, 0, 127, 127); }
void GuidePlayProgram13(void) { SsUtKeyOn(g_GuideVab, 13, 0, 60, 0, 127, 127); }
