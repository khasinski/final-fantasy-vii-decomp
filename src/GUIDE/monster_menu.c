//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "monster.h"

GuideHero* g_HeroData;
GuideMonster* g_Monsters;
GuideSummon* g_SublistData;
char (*g_AreaNames)[32];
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
s32 g_MonsterPad;
s32 g_MonsterScroll;

extern GuideWindow g_Window1;
extern GuideWindow g_Window2;
extern GuideWindow g_Window4;
extern GuideList g_HeroWindowScript[];
extern GuideList g_ListWindowScript[];
extern void* g_WindowTextPtr;
extern u8 g_HeroText[];
extern u8 g_SublistText[];
extern char g_MonsterTextBuf[1024];
extern char g_SortHeaderText[];
extern char g_SortPromptText[];
extern GuideArchiveEntry g_SortStreams[];
extern u16 g_Input1;
extern s16 g_MenuSelection;
extern u8 g_FileOpen;
extern u8 g_BankBody[];
extern u8 g_AreaDataBuf[];
extern s16 g_ListSprite[];
extern GuideCursor g_Cursor[];

s32 GuideHitTestBack(void) {
    if (g_Cursor[0].x >= 30 && g_Cursor[0].x <= 66 && g_Cursor[0].y >= 11 && g_Cursor[0].y <= 21) {
        if (g_Input1 & 0x8A0) {
            return 1;
        }
    }
    return 0;
}

void GuideLoadMonsterData(void) {
    GuideSpriteSpec spec;
    s32 reload = 0;
    s32 i;

    switch (g_FileOpen) {
    case 1:
        GuideWaitRead(0);
        if (g_MenuSelection == 2) {
            reload = 3;
        }
        break;
    case 2:
        break;
    case 0:
    default:
        reload = 1;
        break;
    }
    GuideCloseIfOpen();
    g_MonsterState = 1;
    g_Cursor[0].state = 0;
    switch (g_MenuSelection) {
    case 0:
        if (reload != 0) {
            GuideOpenArchive("TEXT\\MLIST.LPK");
            GuideSeekFile(0xA800);
            GuideReadArchiveSync(g_BankBody, 1853);
            GuideCloseFile();
        }
        g_HeroData = (GuideHero*)g_BankBody;
        GuideOpenWindow(&g_Window2, g_HeroWindowScript);
        GuideResetWindow(&g_Window2);
        g_WindowTextPtr = g_HeroText;
        memset(&spec, 0, sizeof(spec));
        spec.flags = 16;
        spec.style = 1;
        spec.kind = 5;
        g_ListSprite[0] = GuideCreateSprite(&spec);
        GuideSetSpriteRect(g_ListSprite[0], 128, 44, 160, 140);
        GuideSetSpriteColor(g_ListSprite[0], 0, 0, 255, 8);
        break;
    case 1:
        if (reload != 0) {
            GuideOpenArchive("TEXT\\MLIST.LPK");
            GuideSeekFile(0xE800);
            GuideReadArchiveSync(g_BankBody, 1980);
            GuideCloseFile();
        }
        g_SublistData = (GuideSummon*)g_BankBody;
        GuideOpenWindow(&g_Window2, g_HeroWindowScript);
        GuideResetWindow(&g_Window2);
        g_WindowTextPtr = g_SublistText;
        memset(&spec, 0, sizeof(spec));
        spec.flags = 16;
        spec.style = 1;
        spec.kind = 5;
        g_ListSprite[0] = GuideCreateSprite(&spec);
        GuideSetSpriteRect(g_ListSprite[0], 128, 44, 352, 126);
        GuideSetSpriteColor(g_ListSprite[0], 0, 0, 255, 8);
        break;
    case 2:
        if (reload == 1) {
            GuideOpenArchive("TEXT\\MLIST.LPK");
            GuideSeekFile(0);
            GuideReadArchiveSync(g_BankBody, 0xA716);
            GuideCloseFile();
        }
        g_Monsters = (GuideMonster*)g_BankBody;
        if (reload != 0) {
            GuideOpenArchive("TEXT\\MLIST.LPK");
            GuideSeekFile(0xB000);
            GuideReadArchiveSync(g_AreaDataBuf, 805);
            GuideCloseFile();
        }
        g_AreaNames = (char (*)[32])g_AreaDataBuf;
        if (reload != 0) {
            for (i = 0; i < 6; i++) {
                GuideOpenArchive("TEXT\\MLIST.LPK");
                GuideSeekFile(g_SortStreams[i].offset);
                GuideReadArchiveSync(g_AreaDataBuf + 0x1000 + i * 0x800, g_SortStreams[i].size);
                GuideCloseFile();
            }
        }
        strcpy(g_MonsterTextBuf, g_SortHeaderText);
        GuideOpenWindow(&g_Window2, g_ListWindowScript);
        GuideResetWindow(&g_Window2);
        memset(&spec, 0, sizeof(spec));
        spec.flags = 16;
        spec.style = 1;
        spec.kind = 5;
        g_ListSprite[0] = GuideCreateSprite(&spec);
        GuideSetSpriteRect(g_ListSprite[0], 128, 44, 376, 14);
        GuideSetSpriteColor(g_ListSprite[0], 0, 0, 255, 8);
        g_MonsterArea = 0;
        g_MonsterCursor = 0;
        g_MonsterPage = 0;
        g_MonsterScroll = 0;
        g_AreaPage = 0;
        g_MonsterReverse = 0;
        g_MonsterSort = 0;
        break;
    }
    GuidePlayProgram11();
}

void GuideUpdateMonsterMenu(void) {
    s32 result;

    GuideUpdateWindow(&g_Window1);
    result = GuideWindowResult(&g_Window1);
    if (result != -1) {
        GuideUpdateCursor(g_Cursor, result);
        if (result != g_MenuSelection && result != -1) {
            GuidePlayProgram10();
            GuideCloseIfOpen();
        }
        g_MenuSelection = result;
        if (g_FileOpen == 0) {
            g_HeroCursor = 0;
            g_SublistCursor = 0;
            GuideOpenArchive("TEXT\\MLIST.LPK");
            g_FileOpen = 1;
            switch (g_MenuSelection) {
            case 0:
                GuideSeekFile(0xA800);
                GuideReadArchive(g_BankBody, 1853);
                break;
            case 1:
                GuideSeekFile(0xE800);
                GuideReadArchive(g_BankBody, 1980);
                break;
            case 2:
                GuideSeekFile(0);
                GuideReadArchive(g_BankBody, 0xA716);
                break;
            }
        }
        if (g_Input1 & 0x8A0) {
            g_MonsterState = 99;
            g_MonsterSubstate = 1;
        } else if (g_Input1 & 0x40) {
            GuideCloseIfOpen();
        }
    }
}

void GuideOpenMonsterSort(void) {
    GuideSpriteSpec spec;

    g_MonsterState = 2;
    g_MonsterReverse = 0;
    GuideFreeSprite(g_ListSprite[0]);
    GuideCloseWindow(&g_Window2);
    GuideOpenWindow(&g_Window2, g_ListWindowScript);
    GuideResetWindow(&g_Window2);
    if (g_MonsterSort != 0) {
        strcpy(g_MonsterTextBuf, g_SortPromptText);
    } else {
        GuideFormatAreaPage(0);
    }
    memset(&spec, 0, sizeof(spec));
    spec.flags = 16;
    spec.style = 1;
    spec.kind = 5;
    g_ListSprite[0] = GuideCreateSprite(&spec);
    if (g_MonsterSort != 0) {
        GuideSetSpriteRect(g_ListSprite[0], 128, 44, 96, 14);
    } else {
        GuideSetSpriteRect(g_ListSprite[0], 128, 44, 376, 140);
    }
    GuideSetSpriteColor(g_ListSprite[0], 0, 0, 255, 8);
    GuidePlayProgram11();
}

void GuideUpdateMonsterSort(void) {
    // Keeps the 48-byte frame used for sort input.
    char unused[16];
    s32 prev = g_MonsterSort;
    s32 hit = GuideUpdateSortInput();

    if (g_Input1 == 0x2000) {
        if (g_MonsterSort < 5) {
            g_MonsterSort++;
        }
    }
    if (g_Input1 == 0x8000) {
        if (g_MonsterSort != 0) {
            g_MonsterSort--;
        }
    }
    if (g_Input1 == 0x40 || GuideHitTestBack()) {
        g_MonsterState = 127;
        g_MonsterSubstate = 0;
        g_Input1 |= 0x8A0;
    } else if ((g_MonsterPad & 0x8A0) || hit == 0) {
        g_MonsterState = 101;
    } else {
        if (prev != g_MonsterSort) {
            GuidePlayProgram10();
        }
        g_Highlights[HIGHLIGHT_LIST].active = 1;
        g_Highlights[HIGHLIGHT_LIST].border.attribute = 0;
        g_Highlights[HIGHLIGHT_LIST].border.r = 0;
        g_Highlights[HIGHLIGHT_LIST].border.g = 128;
        g_Highlights[HIGHLIGHT_LIST].border.b = 0;
        g_Highlights[HIGHLIGHT_LIST].border.y = -76;
        g_Highlights[HIGHLIGHT_LIST].border.width = 56;
        g_Highlights[HIGHLIGHT_LIST].border.height = 14;
        g_Highlights[HIGHLIGHT_LIST].border.x = g_MonsterSort * 64 - 128;
        if (GuideInputType(0) == 4) {
            GuideSetCursorPos(g_Cursor, g_MonsterSort * 64 + 168, 37);
        }
        GuideUpdateWindow(&g_Window2);
    }
}

void GuideOpenMonsterList(void) {
    GuideSpriteSpec spec;

    g_MonsterState = 3;
    GuideFreeSprite(g_ListSprite[0]);
    GuideCloseWindow(&g_Window2);
    GuideCloseWindow(&g_Window4);
    GuideOpenWindow(&g_Window2, g_ListWindowScript);
    GuideResetWindow(&g_Window2);
    GuideListMonsters();
    if (g_MonsterSort != 0) {
        GuideFormatMonsterPage(0);
    } else {
        GuideFormatAreaMonsters();
    }
    memset(&spec, 0, sizeof(spec));
    spec.flags = 16;
    spec.style = 1;
    spec.kind = 5;
    g_ListSprite[0] = GuideCreateSprite(&spec);
    GuideSetSpriteRect(g_ListSprite[0], 128, 44, 376, 140);
    GuideSetSpriteColor(g_ListSprite[0], 0, 0, 255, 8);
    GuidePlayProgram11();
}
