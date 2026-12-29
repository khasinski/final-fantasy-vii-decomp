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
    s16 pad00;
    s16 kind;
    s16 pad04;
    s16 pad06;
    s16 x;
    s16 y;
    u8 pad0C[120];
} GuideSpriteSpec;

typedef struct {
    s32 state;
    u16 x;
    u16 y;
} GuideCursor;

typedef struct {
    u32 offset;
    u32 size;
} GuideStreamEntry;

void* g_HeroData;
void* g_Monsters;
void* g_SublistData;
void* g_AreaNames;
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
extern GuideLine g_HeroWindowScript[];
extern GuideLine g_ListWindowScript[];
extern void* g_WindowTextPtr;
extern u8 g_HeroText[];
extern u8 g_SublistText[];
extern char g_MonsterTextBuf[1024];
extern char g_SortHeaderText[];
extern char g_SortPromptText[];
extern GuideStreamEntry g_SortStreams[];
extern u16 g_Input1;
extern s16 g_MenuSelection;
extern u8 g_ArchiveLoaded;
extern u8 g_MonsterDataBuf[];
extern u8 g_AreaDataBuf[];
extern s16 g_ListSprite[];
extern GuideHighlightBox g_ListHighlight;
extern GuideCursor g_Cursor[];

void* memset(void* dst, s32 value, s32 size);
void GuideCloseWindow(GuideWindow* window);
void GuideOpenWindow(GuideWindow* window, GuideLine* script);
void GuideResetWindow(GuideWindow* window);
void GuideUpdateWindow(GuideWindow* window);
s32 GuideWindowResult(GuideWindow* window);
void GuideCloseIfOpen(void);
void GuidePlayProgram10(void);
void GuidePlayProgram11(void);
s32 GuideHitTestBack(void);
void GuideListMonsters(void);
void GuideFormatAreaPage(s32 direction);
void GuideFormatMonsterPage(s32 direction);
void GuideFormatAreaMonsters(void);
s32 GuideUpdateSortInput(void);
void GuideOpenArchive(const char* path);
void GuideSeekArchive(u32 offset);
void GuideReadArchive(void* dst, u32 size);
void GuideReadArchiveSync(void* dst, u32 size);
void GuideWaitArchive(s32 mode);
s32 GuideInputType(s32 port);
void GuideSetCursorPos(void* cursor, s32 x, s32 y);
void GuideUpdateCursor(void* cursor, s32 selection);
s16 GuideCreateSprite(GuideSpriteSpec* spec);
void GuideFreeSprite(s16 sprite);
void GuideSetSpriteRect(s16 sprite, s32 x, s32 y, s32 w, s32 h);
void GuideSetSpriteColor(s16 sprite, s32 r, s32 g, s32 b, s32 alpha);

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

    switch (g_ArchiveLoaded) {
    case 1:
        GuideWaitArchive(0);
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
            GuideSeekArchive(0xA800);
            GuideReadArchiveSync(g_MonsterDataBuf, 1853);
            GuideCloseFile();
        }
        g_HeroData = g_MonsterDataBuf;
        GuideOpenWindow(&g_Window2, g_HeroWindowScript);
        GuideResetWindow(&g_Window2);
        g_WindowTextPtr = g_HeroText;
        memset(&spec, 0, sizeof(spec));
        spec.x = 16;
        spec.y = 1;
        spec.kind = 5;
        g_ListSprite[0] = GuideCreateSprite(&spec);
        GuideSetSpriteRect(g_ListSprite[0], 128, 44, 160, 140);
        GuideSetSpriteColor(g_ListSprite[0], 0, 0, 255, 8);
        break;
    case 1:
        if (reload != 0) {
            GuideOpenArchive("TEXT\\MLIST.LPK");
            GuideSeekArchive(0xE800);
            GuideReadArchiveSync(g_MonsterDataBuf, 1980);
            GuideCloseFile();
        }
        g_SublistData = g_MonsterDataBuf;
        GuideOpenWindow(&g_Window2, g_HeroWindowScript);
        GuideResetWindow(&g_Window2);
        g_WindowTextPtr = g_SublistText;
        memset(&spec, 0, sizeof(spec));
        spec.x = 16;
        spec.y = 1;
        spec.kind = 5;
        g_ListSprite[0] = GuideCreateSprite(&spec);
        GuideSetSpriteRect(g_ListSprite[0], 128, 44, 352, 126);
        GuideSetSpriteColor(g_ListSprite[0], 0, 0, 255, 8);
        break;
    case 2:
        if (reload == 1) {
            GuideOpenArchive("TEXT\\MLIST.LPK");
            GuideSeekArchive(0);
            GuideReadArchiveSync(g_MonsterDataBuf, 0xA716);
            GuideCloseFile();
        }
        g_Monsters = g_MonsterDataBuf;
        if (reload != 0) {
            GuideOpenArchive("TEXT\\MLIST.LPK");
            GuideSeekArchive(0xB000);
            GuideReadArchiveSync(g_AreaDataBuf, 805);
            GuideCloseFile();
        }
        g_AreaNames = g_AreaDataBuf;
        if (reload != 0) {
            for (i = 0; i < 6; i++) {
                GuideOpenArchive("TEXT\\MLIST.LPK");
                GuideSeekArchive(g_SortStreams[i].offset);
                GuideReadArchiveSync(g_AreaDataBuf + 0x1000 + i * 0x800, g_SortStreams[i].size);
                GuideCloseFile();
            }
        }
        strcpy(g_MonsterTextBuf, g_SortHeaderText);
        GuideOpenWindow(&g_Window2, g_ListWindowScript);
        GuideResetWindow(&g_Window2);
        memset(&spec, 0, sizeof(spec));
        spec.x = 16;
        spec.y = 1;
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
        if (g_ArchiveLoaded == 0) {
            g_HeroCursor = 0;
            g_SublistCursor = 0;
            GuideOpenArchive("TEXT\\MLIST.LPK");
            g_ArchiveLoaded = 1;
            switch (g_MenuSelection) {
            case 0:
                GuideSeekArchive(0xA800);
                GuideReadArchive(g_MonsterDataBuf, 1853);
                break;
            case 1:
                GuideSeekArchive(0xE800);
                GuideReadArchive(g_MonsterDataBuf, 1980);
                break;
            case 2:
                GuideSeekArchive(0);
                GuideReadArchive(g_MonsterDataBuf, 0xA716);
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
    spec.x = 16;
    spec.y = 1;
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
        g_ListHighlight.active = 1;
        g_ListHighlight.mode = 0;
        g_ListHighlight.r = 0;
        g_ListHighlight.g = 128;
        g_ListHighlight.b = 0;
        g_ListHighlight.y = -76;
        g_ListHighlight.w = 56;
        g_ListHighlight.h = 14;
        g_ListHighlight.x = g_MonsterSort * 64 - 128;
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
    spec.x = 16;
    spec.y = 1;
    spec.kind = 5;
    g_ListSprite[0] = GuideCreateSprite(&spec);
    GuideSetSpriteRect(g_ListSprite[0], 128, 44, 376, 140);
    GuideSetSpriteColor(g_ListSprite[0], 0, 0, 255, 8);
    GuidePlayProgram11();
}
