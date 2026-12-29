//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "window.h"

#define MONSTERS 296
#define AREAS 75

typedef struct {
    char name[32];
    char level[4];
    char hp[10];
    char mp[6];
    char experience[8];
    char ap[6];
    char gil[6];
    char items[3][64];
    char details[396];
    s32 areaCount;
    struct {
        s32 id;
    } areas[15];
} GuideMonster;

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
    u32 offset;
    u32 size;
} GuideArchiveEntry;

GuideMonster* g_Monsters;
char (*g_AreaNames)[32];
s32 g_MonsterCursor;
s32 g_MonsterPage;
s32 g_HeroCursor;
s32 g_SublistCursor;
s32 g_MonsterArea;
s32 g_AreaPage;
s32 g_MonsterState;
s32 g_MonsterSubstate;
s32 g_MonsterPad;
s32 g_MonsterCount;

extern GuideWindow g_Window2;
extern GuideWindow g_Window4;
extern GuideLine g_ListWindowScript[];
extern GuideLine g_PageWindowScript[];
extern char g_MonsterTextBuf[1024];
extern s16 g_MonsterList[MONSTERS];
extern char g_HalfSpace[];
extern char g_FullSpace[];
extern char g_FullSpaceNewline[];
extern u16 g_Input1;
extern u8 g_ArchiveLoaded;
extern u8 g_PreviewBuf[];
extern GuideHighlightBox g_ListHighlight;
extern u8 g_Cursor[];
extern GuideArchiveEntry g_HeroEntries[];
extern GuideArchiveEntry g_SublistEntries[];
extern char g_SublistArchives[][32];

char* strcat(char* dst, const char* src);
s32 strlen(const char* s);
void* memset(void* dst, s32 value, s32 size);
void GuideCloseWindow(GuideWindow* window);
void GuideOpenWindow(GuideWindow* window, GuideLine* script);
void GuideResetWindow(GuideWindow* window);
void GuideUpdateWindow(GuideWindow* window);
void GuideCloseIfOpen(void);
void GuidePlayProgram10(void);
void GuidePlayProgram11(void);
void GuideFormatPageNumber(s32 page, s32 kind);
s32 GuideHitTestBack(void);
s32 GuideUpdateHeroInput(void);
s32 GuideUpdateSublistInput(void);
void GuideOpenArchive(const char* path);
void GuideSeekArchive(u32 offset);
void GuideReadArchive(void* dst, u32 size);
s32 GuideInputType(s32 port);
void GuideSetCursorPos(void* cursor, s32 x, s32 y);

void GuideFormatAreaPage(s32 direction) {
    char buf[32];
    s32 prevPage = g_AreaPage;
    s32 index;
    s32 count;
    s32 len;

    switch (direction) {
    case 0:
        break;
    case 1:
        if (prevPage != 0) {
            g_AreaPage = prevPage - 1;
            g_MonsterArea -= 20;
            GuidePlayProgram11();
        }
        break;
    case 2:
        if (prevPage < 3) {
            g_AreaPage = prevPage + 1;
            g_MonsterArea += 20;
            if (g_MonsterArea > 74) {
                g_MonsterArea = 74;
            }
            GuidePlayProgram11();
        }
        break;
    }
    GuideCloseWindow(&g_Window4);
    GuideOpenWindow(&g_Window4, g_PageWindowScript);
    GuideResetWindow(&g_Window4);
    GuideFormatPageNumber(g_AreaPage, 3);
    if (prevPage != g_MonsterArea / 20 || direction == 0) {
        GuideCloseWindow(&g_Window2);
        GuideOpenWindow(&g_Window2, g_ListWindowScript);
        GuideResetWindow(&g_Window2);
        memset(g_MonsterTextBuf, 0, 1024);
        index = g_AreaPage * 20;
        for (count = 0; count < 20; count++, index++) {
            if (index >= AREAS) {
                break;
            }
            switch (index) {
            case 9:
                strcpy(buf, "@グﾗｽﾗﾝ@ドｴﾘｱ(湿地帯)");
                break;
            case 69:
                strcpy(buf, "魔晄ｷｬﾉﾝ(ｼｽﾀｰﾚｲ)");
                break;
            default:
                strcpy(buf, g_AreaNames[index]);
                break;
            }
            strcat(g_MonsterTextBuf, buf);
            len = strlen(buf);
            if (len < 22) {
                if (len & 1) {
                    len++;
                    strcat(g_MonsterTextBuf, g_HalfSpace);
                }
                len = 22 - len;
                while (len > 0) {
                    strcat(g_MonsterTextBuf, g_FullSpace);
                    len -= 2;
                }
            }
            if (count & 1) {
                strcat(g_MonsterTextBuf, g_FullSpaceNewline);
            } else {
                strcat(g_MonsterTextBuf, g_FullSpace);
            }
        }
    }
}

void GuideUpdateHeroList(void) {
    char unused[16];
    s32 prev = g_HeroCursor;
    s32 hit = GuideUpdateHeroInput();

    if (g_Input1 == 0x1000) {
        if (g_HeroCursor != 0) {
            g_HeroCursor--;
        }
    }
    if (g_Input1 == 0x4000) {
        if (g_HeroCursor < 9) {
            g_HeroCursor++;
        }
    }
    if (prev != g_HeroCursor) {
        GuidePlayProgram10();
        GuideCloseIfOpen();
    }
    if (g_ArchiveLoaded == 0) {
        GuideOpenArchive("\\HERO\\HERO.FFD");
        GuideSeekArchive(g_HeroEntries[g_HeroCursor].offset);
        GuideReadArchive(g_PreviewBuf, g_HeroEntries[g_HeroCursor].size);
        g_ArchiveLoaded = 1;
    }
    GuideUpdateWindow(&g_Window2);
    g_ListHighlight.active = 1;
    g_ListHighlight.mode = 0;
    g_ListHighlight.r = 0;
    g_ListHighlight.g = 128;
    g_ListHighlight.b = 0;
    g_ListHighlight.x = -126;
    g_ListHighlight.y = g_HeroCursor * 14 - 76;
    g_ListHighlight.w = 156;
    g_ListHighlight.h = 14;
    if (GuideInputType(0) == 4) {
        GuideSetCursorPos(g_Cursor, 266, g_HeroCursor * 14 + 37);
    }
    if ((g_Input1 & 0x40) || GuideHitTestBack()) {
        g_MonsterState = 127;
        g_MonsterSubstate = 0;
        g_Input1 |= 0x8A0;
        GuideCloseIfOpen();
    } else if ((g_MonsterPad & 0x8A0) || hit == 0) {
        g_MonsterState = 100;
        g_MonsterSubstate = 1;
    }
}

void GuideUpdateSublist(void) {
    char unused[16];
    s32 prev = g_SublistCursor;
    s32 hit = GuideUpdateSublistInput();

    if (g_Input1 == 0x1000) {
        if (g_SublistCursor >= 2) {
            g_SublistCursor -= 2;
        }
    }
    if (g_Input1 == 0x4000) {
        if (g_SublistCursor < 16) {
            g_SublistCursor += 2;
        }
    }
    if (g_Input1 == 0x8000) {
        if (g_SublistCursor & 1) {
            g_SublistCursor--;
        }
    }
    if (g_Input1 == 0x2000) {
        if (!(g_SublistCursor & 1)) {
            g_SublistCursor++;
        }
    }
    if (prev != g_SublistCursor) {
        GuidePlayProgram10();
        GuideCloseIfOpen();
    }
    if (g_ArchiveLoaded == 0) {
        prev = g_SublistCursor / 9;
        GuideOpenArchive(g_SublistArchives[prev]);
        GuideSeekArchive(g_SublistEntries[g_SublistCursor].offset);
        GuideReadArchive(g_PreviewBuf, g_SublistEntries[g_SublistCursor].size);
        g_ArchiveLoaded = 1;
    }
    GuideUpdateWindow(&g_Window2);
    g_ListHighlight.active = 1;
    g_ListHighlight.mode = 0;
    g_ListHighlight.r = 0;
    g_ListHighlight.g = 128;
    g_ListHighlight.b = 0;
    g_ListHighlight.x = (g_SublistCursor % 2) * 175 - 126;
    g_ListHighlight.y = (g_SublistCursor / 2) * 14 - 76;
    g_ListHighlight.w = 175;
    g_ListHighlight.h = 14;
    if (GuideInputType(0) == 4) {
        GuideSetCursorPos(g_Cursor, (g_SublistCursor % 2) * 175 + 285, (g_SublistCursor / 2) * 14 + 37);
    }
    if ((g_Input1 & 0x40) || GuideHitTestBack()) {
        g_MonsterState = 127;
        g_MonsterSubstate = 0;
        g_Input1 |= 0x8A0;
        GuideCloseIfOpen();
    } else if ((g_MonsterPad & 0x8A0) || hit == 0) {
        g_MonsterState = 100;
        g_MonsterSubstate = 1;
    }
}

void GuideFormatMonsterPage(s32 direction) {
    s32 prevPage = g_MonsterPage;
    s32 index;
    s32 count;
    s32 len;

    switch (direction) {
    case 0:
        break;
    case 1:
        if (prevPage != 0) {
            g_MonsterPage = prevPage - 1;
            g_MonsterCursor -= 20;
            GuidePlayProgram11();
        }
        break;
    case 2:
        if (prevPage < 14) {
            g_MonsterPage = prevPage + 1;
            g_MonsterCursor += 20;
            if (g_MonsterCursor > 296) {
                g_MonsterCursor = 295;
            }
            GuidePlayProgram11();
        }
        break;
    }
    GuideCloseWindow(&g_Window4);
    GuideOpenWindow(&g_Window4, g_PageWindowScript);
    GuideResetWindow(&g_Window4);
    GuideFormatPageNumber(g_MonsterPage, 2);
    if (prevPage != g_MonsterPage || direction == 0) {
        GuideCloseWindow(&g_Window2);
        GuideOpenWindow(&g_Window2, g_ListWindowScript);
        GuideResetWindow(&g_Window2);
        memset(g_MonsterTextBuf, 0, 1024);
        index = g_MonsterPage * 20;
        for (count = 0; count < 20; count++, index++) {
            if (index >= MONSTERS) {
                break;
            }
            strcat(g_MonsterTextBuf, g_Monsters[g_MonsterList[index]].name);
            len = strlen(g_Monsters[g_MonsterList[index]].name);
            if (len < 22) {
                if (len & 1) {
                    len++;
                    strcat(g_MonsterTextBuf, g_HalfSpace);
                }
                len = 22 - len;
                while (len > 0) {
                    strcat(g_MonsterTextBuf, g_FullSpace);
                    len -= 2;
                }
            }
            if (count & 1) {
                strcat(g_MonsterTextBuf, g_FullSpaceNewline);
            } else {
                strcat(g_MonsterTextBuf, g_FullSpace);
            }
        }
        if (direction != 0) {
            g_MonsterCursor = g_MonsterPage * 20;
        }
    }
}

void GuideFormatAreaMonsters(void) {
    s32 i;
    s32 len;

    GuideCloseWindow(&g_Window2);
    GuideOpenWindow(&g_Window2, g_ListWindowScript);
    GuideResetWindow(&g_Window2);
    memset(g_MonsterTextBuf, 0, 1024);
    for (i = 0; i < g_MonsterCount; i++) {
        strcat(g_MonsterTextBuf, g_Monsters[g_MonsterList[i]].name);
        len = strlen(g_Monsters[g_MonsterList[i]].name);
        if (len < 22) {
            if (len & 1) {
                len++;
                strcat(g_MonsterTextBuf, g_HalfSpace);
            }
            len = 22 - len;
            while (len > 0) {
                strcat(g_MonsterTextBuf, g_FullSpace);
                len -= 2;
            }
        }
        if (i & 1) {
            strcat(g_MonsterTextBuf, g_FullSpaceNewline);
        } else {
            strcat(g_MonsterTextBuf, g_FullSpace);
        }
    }
}
