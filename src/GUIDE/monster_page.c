//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "monster.h"
#include "audio.h"
#include "map.h"

// The page of the monsters: a menu with the heroes, the summons and the sorted or divided list of the monsters.

#define CONFIRM_TIME 8 // frames a choice stays lit

s32 g_MonsterCursor;
s32 g_MonsterPage;
s32 g_HeroCursor;
s32 g_SublistCursor;
s32 g_MonsterSort;
s32 g_MonsterReverse;
s32 g_MonsterArea;
s32 g_AreaPage;
s32 g_MonsterState;
s32 g_MonsterSubstate;
s32 g_PrevCursorX;
s32 g_PrevCursorY;
s32 g_MonsterPad;
s32 g_MonsterScroll;
s32 g_MonsterDetailWait;
s32 g_SavedCursorX;
s32 g_SavedCursorY;
s32 g_MonsterInputDelay;

extern GuideWindow g_Window0, g_Window1, g_Window2, g_Window4;
extern GuideList g_ItemTitleScript[], g_MonsterMenuScript[], g_HeroWindowScript[], g_ListWindowScript[];
extern void* g_WindowTextPtr;
extern u8 g_HeroText[], g_SublistText[];
extern char g_MonsterTextBuf[1024];
extern char g_SortHeaderText[], g_SortPromptText[];
extern GuidePage g_RideMenuPage, g_MonsterPageA, g_MonsterPageB, g_MonsterPageC;
extern GuideCursor g_Cursor[];
extern GuideCursorPoint g_MonsterMenuPoints[];
extern GuideAudioFiles g_MonsterAudio;
extern GuideCallback g_OnMonsterBankReady;
extern s16 g_Sprites[], g_ListSprite[];
extern s16 g_MenuSelection;
extern s16 g_MonsterUnused; // only cleared, never read
extern s16 g_GuideAudioState, g_GuideSequence;
extern u16 g_Input1;
extern u8 g_DeferBodyRead;
extern u8 g_AlternateBody[], g_BankBody[];

void GuideLoadMonsterData(void);
void GuideUpdateMonsterMenu(void);
void GuideUpdateHeroList(void);
void GuideUpdateSublist(void);
void GuideUpdateMonsterSort(void);
void GuideUpdateMonsterOrder(void);
void GuideUpdateMonsterList(void);
void GuideOpenMonsterSort(void);
void GuideOpenMonsterList(void);
void GuideSetMonsterHighlight(s32 row);

#define CREATE_SPRITE(sprite)                                                                                          \
    memset(&spec, 0, sizeof(spec));                                                                                    \
    spec.flags = 16;                                                                                                   \
    spec.style = 1;                                                                                                    \
    spec.kind = 5;                                                                                                     \
    sprite = GuideCreateSprite(&spec)

void GuideEnterMonsterPage(GuidePage* page, s32 state) {
    GuideSpriteSpec spec;
    RECT bounds = {0, 0, 512, 480};
    GuidePageImage image = {0, 0, g_AlternateBody + 0xD000, g_BankBody};
    s32 i;

    if (state == -1 && (GuidePreviousPage() == &g_RideMenuPage || GuidePreviousPage() == &g_MonsterPageC ||
                        GuidePreviousPage() == &g_MonsterPageB)) {
        setRECT(&bounds, 20, 10, 454, 190);
        GuideSetCursorBounds(g_Cursor, bounds);
        GuideOpenWindow(&g_Window0, g_ItemTitleScript);
        GuideResetWindow(&g_Window0);
        GuideOpenWindow(&g_Window1, g_MonsterMenuScript);
        GuideResetWindow(&g_Window1);
        if (GuidePreviousPage() == &g_MonsterPageC || GuidePreviousPage() == &g_MonsterPageB) {
            GuideOpenWindow(&g_Window2, g_HeroWindowScript);
            GuideResetWindow(&g_Window2);
            if (GuidePreviousPage() == &g_MonsterPageC) {
                g_WindowTextPtr = g_SublistText;
            } else {
                g_WindowTextPtr = g_HeroText;
            }
            GuideUpdateWindow(&g_Window1);
        } else {
            if (g_GuideAudioState != 3) {
                GuideReadBank(&g_MonsterAudio);
            }
            CREATE_SPRITE(g_Sprites[0]);
            GuideSetSpriteRect(g_Sprites[0], 16, 20, 332, 16);
            GuideSetSpriteColor(g_Sprites[0], 0, 0, 255, 8);
            CREATE_SPRITE(g_Sprites[1]);
            GuideSetSpriteRect(g_Sprites[1], 16, 44, 104, 42);
            GuideSetSpriteColor(g_Sprites[1], 0, 0, 255, 8);
            CREATE_SPRITE(g_Sprites[4]);
            GuideSetSpriteRect(g_Sprites[4], 356, 20, 134, 16);
            GuideSetSpriteColor(g_Sprites[4], 0, 0, 255, 8);
            g_MonsterState = 0;
            g_Cursor[0].state = 1;
            for (i = 0; i < HIGHLIGHT_COUNT; i++) {
                g_Highlights[i].active = 0;
            }
        }
        GuideUpdateWindow(&g_Window0);
    } else {
        if (GuidePreviousPage() != &g_RideMenuPage) {
            g_Cursor[0].state = 0;
        } else {
            GuideCloseWindow(&g_Window0);
            GuideOpenWindow(&g_Window0, g_ItemTitleScript);
            GuideResetWindow(&g_Window0);
            GuideCloseWindow(&g_Window1);
            GuideOpenWindow(&g_Window1, g_MonsterMenuScript);
            GuideResetWindow(&g_Window1);
            GuideUpdateWindow(&g_Window0);
            GuideFinishBank(&g_MonsterAudio, 4, 32, 32);
            g_DeferBodyRead = 0;
            g_GuideAudioState = 3;
            GuidePlaySequence(g_GuideSequence, 98, 98);
            GuideCloseIfOpen();
            g_OnMonsterBankReady = NULL;
        }
        if (GuidePreviousPage() == &g_MonsterPageA) {
            if (g_MonsterSort != 0) {
                GuideFormatMonsterPage(0);
            } else {
                GuideFormatAreaMonsters();
            }
        }
        if (GuidePreviousPage() == &g_MonsterPageB) {
            GuideOpenWindow(&g_Window2, g_HeroWindowScript);
            GuideResetWindow(&g_Window2);
            g_WindowTextPtr = g_HeroText;
        }
    }
    if (GuidePreviousPage() == &g_RideMenuPage) {
        g_MonsterUnused = 0;
        g_MenuSelection = 0;
        g_MonsterCursor = 0;
        g_MonsterPage = 0;
        g_HeroCursor = 0;
        g_SublistCursor = 0;
        g_MonsterArea = 0;
        g_AreaPage = 0;
        g_MonsterScroll = 0;
        g_MonsterReverse = 0;
        g_MonsterSort = 0;
    }
    g_Cursor[0].points = g_MonsterMenuPoints;
    g_Cursor[0].pointCount = 3;
    g_MonsterDetailWait = 0;
    g_MonsterInputDelay = 2;
}

void GuideUpdateMonsterLists(GuidePage* page) {
    GuideSpriteSpec spec;

    if (g_MonsterInputDelay != 0) {
        g_MonsterInputDelay--;
    }
    g_PrevCursorX = g_Cursor[0].x;
    g_PrevCursorY = g_Cursor[0].y;
    g_MonsterPad = g_Input1;
    if (GuideInputType(0) == 1 && g_MonsterInputDelay == 0) {
        GuidePollCursor(g_Cursor, 1);
    }
    switch (g_MonsterState) {
    case 0:
        GuideUpdateMonsterMenu();
        break;
    case 1:
        switch (g_MenuSelection) {
        case 0:
            GuideUpdateHeroList();
            break;
        case 1:
            GuideUpdateSublist();
            break;
        case 2:
            GuideUpdateMonsterSort();
            break;
        }
        break;
    case 2:
        g_MonsterCursor = 0;
        g_MonsterPage = 0;
        GuideUpdateMonsterOrder();
        break;
    case 3:
        GuideUpdateMonsterList();
        break;
    case 99:
        if (g_MonsterDetailWait == CONFIRM_TIME) {
            if (g_MonsterSubstate == 1) {
                GuideLoadMonsterData();
            }
            g_MonsterDetailWait = 0;
        } else {
            g_MonsterDetailWait++;
        }
        break;
    case 100:
        if (g_MonsterDetailWait == CONFIRM_TIME) {
            g_MonsterState = 1;
            switch (g_MenuSelection) {
            case 0:
                GuideRequestPage(&g_MonsterPageB);
                break;
            case 1:
                GuideRequestPage(&g_MonsterPageC);
                break;
            }
            g_MonsterDetailWait = 0;
            GuidePlayProgram11();
        } else {
            g_MonsterDetailWait++;
        }
        break;
    case 101:
        if (g_MonsterDetailWait == CONFIRM_TIME) {
            GuideOpenMonsterSort();
            g_Highlights[HIGHLIGHT_LIST].active = 0;
            g_MonsterDetailWait = 0;
        } else {
            g_MonsterDetailWait++;
        }
        break;
    case 102:
        if (g_MonsterDetailWait == CONFIRM_TIME) {
            GuideOpenMonsterList();
            g_Highlights[HIGHLIGHT_SUBLIST].active = 0;
            g_MonsterDetailWait = 0;
        } else {
            g_MonsterDetailWait++;
        }
        break;
    case 103:
        if (g_MonsterDetailWait == CONFIRM_TIME) {
            GuideRequestPage(&g_MonsterPageA);
            g_Highlights[HIGHLIGHT_ITEM].active = 0;
            g_MonsterDetailWait = 0;
            g_MonsterState = g_MonsterSubstate;
            GuidePlayProgram11();
        } else {
            g_MonsterDetailWait++;
        }
        break;
    case 126:
    case 127:
        GuideSetCursorPos(g_Cursor, 52, 15);
        if (g_MonsterDetailWait == CONFIRM_TIME) {
            if (g_MonsterSubstate == 0) {
                GuideFreeSprite(g_ListSprite[0]);
                GuideCloseWindow(&g_Window2);
                g_Highlights[HIGHLIGHT_LIST].active = 0;
                g_Cursor[0].state = 1;
                g_Cursor[0].points = g_MonsterMenuPoints;
                g_Cursor[0].pointCount = 4; // the menu has only three
                g_MonsterState = g_MonsterSubstate;
            }
            if (g_MonsterSubstate == 1) {
                GuideFreeSprite(g_ListSprite[0]);
                GuideCloseWindow(&g_Window2);
                GuideCloseWindow(&g_Window4);
                GuideOpenWindow(&g_Window2, g_ListWindowScript);
                GuideResetWindow(&g_Window2);
                strcpy(g_MonsterTextBuf, g_SortHeaderText);
                CREATE_SPRITE(g_ListSprite[0]);
                GuideSetSpriteRect(g_ListSprite[0], 128, 44, 376, 14);
                GuideSetSpriteColor(g_ListSprite[0], 0, 0, 255, 8);
                g_Highlights[HIGHLIGHT_SUBLIST].active = 0;
                g_MonsterState = g_MonsterSubstate;
            }
            if (g_MonsterSubstate == 2) {
                GuideFreeSprite(g_ListSprite[0]);
                GuideCloseWindow(&g_Window2);
                GuideCloseWindow(&g_Window4);
                GuideOpenWindow(&g_Window2, g_ListWindowScript);
                GuideResetWindow(&g_Window2);
                if (g_MonsterSort != 0) {
                    strcpy(g_MonsterTextBuf, g_SortPromptText);
                } else {
                    GuideFormatAreaPage(0);
                }
                CREATE_SPRITE(g_ListSprite[0]);
                if (g_MonsterSort != 0) {
                    GuideSetSpriteRect(g_ListSprite[0], 128, 44, 96, 14);
                } else {
                    GuideSetSpriteRect(g_ListSprite[0], 128, 44, 376, 140);
                }
                GuideSetSpriteColor(g_ListSprite[0], 0, 0, 255, 8);
                g_Highlights[HIGHLIGHT_ITEM].active = 0;
                g_MonsterState = g_MonsterSubstate;
            }
            g_MonsterDetailWait = 0;
            GuidePlayProgram13();
        } else {
            g_MonsterDetailWait++;
        }
        break;
    case 255:
        if (g_MonsterDetailWait == CONFIRM_TIME) {
            GuideCloseIfOpen();
            GuideFormatMonsterPage(g_MonsterSubstate);
            g_MonsterState = 3;
            g_MonsterDetailWait = 0;
            if (GuideInputType(0) == 4) {
                GuideSetCursorPos(g_Cursor, g_SavedCursorX, g_SavedCursorY);
            }
        } else {
            g_MonsterDetailWait++;
        }
        break;
    case 511:
        if (g_MonsterDetailWait == CONFIRM_TIME) {
            GuideFormatAreaPage(g_MonsterSubstate);
            g_MonsterState = 2;
            g_MonsterDetailWait = 0;
            if (GuideInputType(0) == 4) {
                GuideSetCursorPos(g_Cursor, g_SavedCursorX, g_SavedCursorY);
            }
        } else {
            g_MonsterDetailWait++;
        }
        break;
    }
    if (g_Input1 & 0x40 && g_MonsterState == 0) {
        GuideFreeAllSprites();
        GuideCloseWindow(&g_Window0);
        GuideCloseWindow(&g_Window1);
    } else {
        GuideSetMonsterHighlight(g_MenuSelection);
        GuideDrawHelpShade();
    }
}
