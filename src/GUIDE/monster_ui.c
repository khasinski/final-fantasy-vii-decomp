//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "map.h"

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
extern s32 g_MonsterMode;
extern s32 g_SelectedTown;
extern GuideMap g_TownTable[];
extern u8 g_AlternateBody[];
extern u8 g_FileOpen;
extern char g_TownArchive[];
extern GuidePage g_MonsterMainPage;
extern GuidePage g_TownPage;
extern GuidePageLink g_TownLink;

void GuideUpdateMonsterPage(void) {
    GuideMap entry;

    if (g_MonsterDelay != 0) {
        g_MonsterDelay--;
    }
    g_MonsterCursorX = g_Cursor[0].x;
    g_MonsterCursorY = g_Cursor[0].y;
    g_MonsterInput = g_Input1;
    if (GuideInputType(0) == 1 && g_MonsterDelay == 0) {
        GuidePollCursor(g_Cursor, 1);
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
            GuideWaitRead(0);
            GuideCloseIfOpen();
            GuideLoadTimSync((u_long*)g_AlternateBody, 512, 0, 0, 480);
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
            GuideOpenArchive(g_TownArchive);
            GuideSeekFile(entry.offset + entry.subOffset);
            GuideBeginPackedRead(g_AlternateBody);
            g_FileOpen = 1;
            GuideRequestPage(&g_TownPage);
            GuideSetPageLink(&g_TownLink);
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
            GuideOpenArchive(g_TownArchive);
            GuideSeekFile(entry.offset + entry.subOffset);
            GuideBeginPackedRead(g_AlternateBody);
            g_FileOpen = 1;
            GuideRequestPage(&g_TownPage);
            GuideSetPageLink(&g_TownLink);
        } else if (g_MonsterPageState == 1) {
            g_MonsterPageState = 0;
            GuidePlayProgram13();
        }
    }
}

void GuideSetMonsterHighlight(s32 row) {
    s32 mode = g_MonsterMode;

    g_MenuHighlight.active = 1;
    g_MenuHighlight.border.attribute = 0;
    g_MenuHighlight.border.r = 0;
    g_MenuHighlight.border.g = 128;
    g_MenuHighlight.border.b = 0;
    if (mode < 2) {
        g_MenuHighlight.border.x = -240;
        g_MenuHighlight.border.y = row * 14 - 76;
        g_MenuHighlight.border.width = 104;
    } else {
        g_MenuHighlight.border.x = -232;
        g_MenuHighlight.border.y = row * 14 - 88;
        if (mode == 2) {
            g_MenuHighlight.border.width = 160;
        } else {
            g_MenuHighlight.border.width = 144;
        }
    }
    g_MenuHighlight.border.height = 14;
}
