//! PSYQ=4.0 G=8 COMM=true
#include "guide.h"

u8 g_FileOpen;

void GuideCloseIfOpen(void) {
    if (g_FileOpen == 1) {
        GuideCloseFile();
        GuideFinishRead();
    }
    g_FileOpen = 0;
}

void GuideNoOp(void) {}

void GuideInitServices(void) { GuideInitAudio(); }

s16 g_GuideVab;

extern GuideConfig g_Config;
extern GuidePage g_OpeningPage;
extern char* g_Paths[39];
extern GuideFile g_FileIndex[39];
extern u8 g_RenderBuffer[];
extern u8 g_PageWork[];
extern u8 g_ImageBuffer[];
extern u8 g_TextTable[];
extern u8 g_PrimaryWindow[];
extern u8 g_Window0[1232];
extern u8 g_Window1[1232];
extern u8 g_Window2[1232];
extern u8 g_Window3[1232];
extern u8 g_Window4[1232];
extern u8 g_DialogData[];
extern s32 g_Light[3];
extern u16 g_PreviousButtons1, g_PreviousButtons2;
extern u16 g_Input1, g_Input2;
extern u16 g_Pad1, g_Pad2;
extern s32 g_MaxDepth;
extern GuideCallback g_UpdateInput;
extern char g_Signature[];

s16 g_Source;
char* g_RootPath;
u8 g_InputEnabled;

void GuideInit(void) {
    // The original copies this unused 512 x 224 rectangle at y = 8 before selecting 512 x 240.
    u8 viewport[8] = {0, 0, 8, 0, 0, 2, 224, 0};

    GuideInitSystem();
    GuideInitGraphics(512, 240, 4, 0, 0);
    GuideInitBuffers();
    GuideInitPad();
    GuideInitCd();
    GuideIndexFiles(g_Paths, g_FileIndex, LEN(g_Paths));
    GuideSetSource(g_Source, g_RootPath);
    g_PreviousButtons1 = g_PreviousButtons2 = 0;
    g_Pad1 = g_Pad2 = 0;
    g_Input1 = g_Input2 = 0;
    GuideInitRenderer(12, 0x21000, g_RenderBuffer, 0);
    GuideSetFont(960, 0, 20, 20, 200, 196, 2, 512);
    g_Light[2] = g_Light[1] = g_Light[0] = 2048;
    GuideSetAmbient(2048, 2048, 2048);
    GuideSetTextTable(0, g_TextTable);
    GuideStart(GuideConfigure(&g_Config, &g_OpeningPage, GuideNoOp, NULL, g_PageWork, g_ImageBuffer, 0x25800,
                              GuideInitServices, g_Signature));
    g_MaxDepth = 4095;
    GuideSetProjection(1000);
    GuideInitWindow(g_PrimaryWindow);
    GuideSetWindowCallback(g_PrimaryWindow);
    GuideInitWindow(g_Window0);
    GuideInitWindow(g_Window1);
    GuideInitWindow(g_Window2);
    GuideInitWindow(g_Window3);
    GuideInitWindow(g_Window4);
    GuideInitDialogs(g_DialogData);
    g_UpdateInput = GuideUpdateInput;
    g_InputEnabled = 0;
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
