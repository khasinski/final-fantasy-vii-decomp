//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "window.h"

typedef struct {
    s32 active;
    s32 mode;
    s16 x;
    s16 y;
    s16 w;
    s16 h;
    u8 r;
    u8 g;
    u8 b;
    u8 pad;
} GuideHighlightBox;

typedef struct {
    s32 state;
    s16 x;
    s16 y;
} GuideCursor;

typedef struct {
    u32 pad00;
    u32 pad04;
    u32 offset;
    u32 subOffset;
    u32 pad10[5];
} GuideTownEntry;

s32 g_MonsterViewerFlag;
s32 g_MonsterCursorX;
s32 g_MonsterCursorY;
s32 g_MonsterInput;
s32 g_MonsterPageState;
s32 g_MonsterNextState;
s32 g_MonsterWait;
s32 g_MonsterDelay;
s32 g_TownIndex;

extern GuideWindow g_Window0;
extern GuideCursor g_Cursor[];
extern u16 g_Input1;
extern u16 g_PageFlags;
extern GuideHighlightBox g_MenuHighlight;
extern s32 g_MonsterMode;
extern s32 g_SelectedTown;
extern GuideTownEntry g_TownTable[];
extern u8 g_TownFadeBuf[];
extern u8 g_ArchiveLoaded;
extern GuidePage g_MonsterMainPage;
extern GuidePage g_TownPage;
extern void* g_TownScript;

s32 GuideInputType(s32 port);
void GuideEnableCursor(void* cursor, s32 enable);
void GuideUpdateTownSelect(void);
void GuideUpdateWindow(GuideWindow* window);
void GuideWaitArchive(s32 mode);
void GuideCloseIfOpen(void);
void GuideDrawTownFade(void* buf, s32 w, s32 x, s32 y, s32 h);
void GuidePlayProgram11(void);
void GuidePlayProgram13(void);
void GuideOpenArchive(const char* path);
void GuideSeekArchive(u32 offset);
void GuideReadTown(void* buf);
void GuideSetTownScript(void* script);

void GuideUpdateMonsterPage(void) {
    GuideTownEntry entry;

    if (g_MonsterDelay != 0) {
        g_MonsterDelay--;
    }
    g_MonsterCursorX = g_Cursor[0].x;
    g_MonsterCursorY = g_Cursor[0].y;
    g_MonsterInput = g_Input1;
    if (GuideInputType(0) == 1 && g_MonsterDelay == 0) {
        GuideEnableCursor(g_Cursor, 1);
    }
    g_PageFlags = 1;
    switch (g_MonsterPageState) {
    case 0:
        GuideUpdateTownSelect();
        GuideUpdateWindow(&g_Window0);
        break;
    case 1:
        if (GuideInputType(0) == 1) {
            g_PageFlags = 1;
        } else {
            g_PageFlags = 0;
        }
        g_MonsterViewerFlag = 0;
        break;
    case 99:
        if (g_MonsterWait == 8) {
            g_MenuHighlight.active = 0;
            g_MonsterPageState = g_MonsterNextState;
            GuideWaitArchive(0);
            GuideCloseIfOpen();
            GuideDrawTownFade(g_TownFadeBuf, 512, 0, 0, 480);
            GuidePlayProgram11();
            g_MonsterWait = 0;
            g_PageFlags = 0;
            GuideRequestPage(&g_MonsterMainPage);
            return;
        }
        g_MonsterWait++;
        break;
    case 199:
        if (g_MonsterWait == 8) {
            g_MonsterPageState = 0;
            entry = g_TownTable[g_SelectedTown];
            GuideOpenArchive("TOWN\\FF_TTOWN.NPK");
            GuideSeekArchive(entry.offset + entry.subOffset);
            GuideReadTown(g_TownFadeBuf);
            g_ArchiveLoaded = 1;
            GuideRequestPage(&g_TownPage);
            GuideSetTownScript(&g_TownScript);
            GuidePlayProgram11();
            g_MonsterWait = 0;
            return;
        }
        g_MonsterWait++;
        break;
    }
    if (g_Input1 & 0x40) {
        if (g_MonsterPageState == 0) {
            g_SelectedTown = g_TownIndex;
            entry = g_TownTable[g_TownIndex];
            GuideOpenArchive("TOWN\\FF_TTOWN.NPK");
            GuideSeekArchive(entry.offset + entry.subOffset);
            GuideReadTown(g_TownFadeBuf);
            g_ArchiveLoaded = 1;
            GuideRequestPage(&g_TownPage);
            GuideSetTownScript(&g_TownScript);
        } else if (g_MonsterPageState == 1) {
            g_MonsterPageState = 0;
            GuidePlayProgram13();
        }
    }
}

void GuideSetMonsterHighlight(s32 row) {
    s32 mode = g_MonsterMode;

    g_MenuHighlight.active = 1;
    g_MenuHighlight.mode = 0;
    g_MenuHighlight.r = 0;
    g_MenuHighlight.g = 128;
    g_MenuHighlight.b = 0;
    if (mode < 2) {
        g_MenuHighlight.x = -240;
        g_MenuHighlight.y = row * 14 - 76;
        g_MenuHighlight.w = 104;
    } else {
        g_MenuHighlight.x = -232;
        g_MenuHighlight.y = row * 14 - 88;
        if (mode == 2) {
            g_MenuHighlight.w = 160;
        } else {
            g_MenuHighlight.w = 144;
        }
    }
    g_MenuHighlight.h = 14;
}
