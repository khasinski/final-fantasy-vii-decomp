//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "window.h"

#define MONSTERS 296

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
    u32 offset;
    u32 size;
} GuideArchiveEntry;

s32 g_MonsterCursor;
s32 g_MonsterPage;
s32 g_MonsterState;
s32 g_MonsterSubstate;
s32 g_MonsterPad;
s32 g_MonsterCount;
s32 g_MonsterScroll;
s32 g_SavedCursorX;
s32 g_SavedCursorY;

extern GuideWindow g_Window2;
extern GuideWindow g_Window4;
extern GuideCursor g_Cursor[];
extern u16 g_Input1;
extern u8 g_ArchiveLoaded;
extern s16 g_MonsterList[MONSTERS];
extern GuideArchiveEntry g_MonsterGroupOffsets[];
extern GuideArchiveEntry g_MonsterImages[];
extern u8 g_PreviewBuf[];
extern GuideHighlightBox g_ListItemHighlight;

void GuideUpdateWindow(GuideWindow* window);
void GuideCloseIfOpen(void);
void GuidePlayProgram10(void);
s32 GuideHitTestBack(void);
s32 GuideInputType(s32 port);
void GuideSetCursorPos(void* cursor, s32 x, s32 y);
s32 GuideUpdatePagedMonsterInput(void);
s32 GuideUpdateAreaMonsterInput(void);
void GuideOpenArchive(const char* path);
void GuideSeekFile(s32 offset);
void GuideReadArchive(void* dst, u32 size);

void GuideUpdatePagedMonsters(void) {
    char unused[152];
    s32 prev = g_MonsterCursor;
    s32 hit;
    s32 local;
    s16 group;
    u32 baseOffset;

    if ((g_Cursor[0].x >= 141 && g_Cursor[0].y >= 10 && g_Cursor[0].x < 190 && g_Cursor[0].y < 22 &&
         (g_Input1 & 0x8A0)) ||
        g_Input1 == 4) {
        if (g_MonsterPage != 0) {
            g_MonsterState = 255;
            g_MonsterSubstate = 1;
            g_Input1 |= 0x8A0;
            if (GuideInputType(0) == 4) {
                g_SavedCursorX = g_Cursor[0].x;
                g_SavedCursorY = g_Cursor[0].y;
                GuideSetCursorPos(g_Cursor, 168, 15);
            }
            return;
        }
    }
    if ((g_Cursor[0].x >= 251 && g_Cursor[0].y >= 10 && g_Cursor[0].x < 300 && g_Cursor[0].y < 22 &&
         (g_Input1 & 0x8A0)) ||
        g_Input1 == 8) {
        if (g_MonsterPage < 14) {
            g_MonsterState = 255;
            g_MonsterSubstate = 2;
            g_Input1 |= 0x8A0;
            if (GuideInputType(0) == 4) {
                g_SavedCursorX = g_Cursor[0].x;
                g_SavedCursorY = g_Cursor[0].y;
                GuideSetCursorPos(g_Cursor, 282, 15);
            }
            return;
        }
    }
    hit = GuideUpdatePagedMonsterInput();
    if ((g_Cursor[0].x >= 122 && g_Cursor[0].y >= 44 && g_Cursor[0].x < 484 && g_Cursor[0].y < 185 &&
         (g_Input1 & 0x8A0)) ||
        (g_MonsterPad & 0x8A0)) {
        hit = 0;
    } else {
        if (g_Input1 == 0x1000) {
            if (g_MonsterPage * 20 + 1 < g_MonsterCursor) {
                g_MonsterCursor -= 2;
            }
        }
        if (g_Input1 == 0x4000) {
            if (g_MonsterCursor < (g_MonsterPage + 1) * 20 - 2 && g_MonsterCursor < 294) {
                g_MonsterCursor += 2;
            }
        }
        if (g_Input1 == 0x8000) {
            if (g_MonsterCursor & 1) {
                g_MonsterCursor--;
            }
        }
        if (g_Input1 == 0x2000) {
            if (!(g_MonsterCursor & 1) && g_MonsterCursor < 295) {
                g_MonsterCursor++;
            }
        }
    }
    if (prev != g_MonsterCursor) {
        GuidePlayProgram10();
        GuideCloseIfOpen();
    }
    if (g_ArchiveLoaded == 0) {
        group = g_MonsterList[g_MonsterCursor] / 10;
        baseOffset = g_MonsterGroupOffsets[group].offset;
        GuideOpenArchive("NPK_MON.NPK");
        GuideSeekFile(baseOffset + g_MonsterImages[g_MonsterList[g_MonsterCursor]].offset);
        GuideReadArchive(g_PreviewBuf, g_MonsterImages[g_MonsterList[g_MonsterCursor]].size);
        g_ArchiveLoaded = 1;
    }
    g_ListItemHighlight.mode = 0;
    g_ListItemHighlight.r = 0;
    g_ListItemHighlight.b = 0;
    g_ListItemHighlight.active = 1;
    g_ListItemHighlight.g = 128;
    local = g_MonsterCursor % 20;
    g_ListItemHighlight.x = (local % 2) * 180 - 131;
    if (local & 1) {
        g_ListItemHighlight.x = (local % 2) * 180 - 115;
    } else {
        g_ListItemHighlight.x = (local % 2) * 180 - 127;
    }
    g_ListItemHighlight.y = (local / 2) * 14 - 76;
    g_ListItemHighlight.w = 180;
    g_ListItemHighlight.h = 14;
    if (GuideInputType(0) == 4) {
        GuideSetCursorPos(g_Cursor, g_ListItemHighlight.x + 416, (local / 2) * 14 + 37);
    }
    GuideUpdateWindow(&g_Window2);
    GuideUpdateWindow(&g_Window4);
    if ((g_Input1 & 0x40) || GuideHitTestBack()) {
        g_MonsterState = 127;
        g_MonsterSubstate = 2;
        g_Input1 |= 0x8A0;
        GuideCloseIfOpen();
    } else if (hit == 0) {
        g_MonsterSubstate = g_MonsterState;
        g_MonsterState = 103;
    }
}

void GuideUpdateAreaMonsters(void) {
    char unused[152];
    s32 prev = g_MonsterScroll;
    s32 hit = GuideUpdateAreaMonsterInput();
    s32 local;
    s16 group;
    u32 baseOffset;

    if ((g_Cursor[0].x >= 122 && g_Cursor[0].y >= 44 && g_Cursor[0].x < 484 && g_Cursor[0].y < 185 &&
         hit == 0) ||
        (g_MonsterPad & 0x8A0)) {
        hit = 0;
    } else {
        if (g_Input1 == 0x1000) {
            if (g_MonsterScroll >= 2) {
                g_MonsterScroll -= 2;
            }
        }
        if (g_Input1 == 0x4000) {
            if (g_MonsterScroll < g_MonsterCount - 2) {
                g_MonsterScroll += 2;
            }
        }
        if (g_Input1 == 0x8000) {
            if (g_MonsterScroll & 1) {
                g_MonsterScroll--;
            }
        }
        if (g_Input1 == 0x2000) {
            if (!(g_MonsterScroll & 1) && g_MonsterScroll < g_MonsterCount - 1) {
                g_MonsterScroll++;
            }
        }
    }
    if (prev != g_MonsterScroll) {
        GuidePlayProgram10();
        GuideCloseIfOpen();
    }
    if (g_ArchiveLoaded == 0) {
        g_MonsterCursor = g_MonsterScroll;
        group = g_MonsterList[g_MonsterScroll] / 10;
        baseOffset = g_MonsterGroupOffsets[group].offset;
        GuideOpenArchive("NPK_MON.NPK");
        GuideSeekFile(baseOffset + g_MonsterImages[g_MonsterList[g_MonsterCursor]].offset);
        GuideReadArchive(g_PreviewBuf, g_MonsterImages[g_MonsterList[g_MonsterCursor]].size);
        g_ArchiveLoaded = 1;
    }
    local = g_MonsterScroll;
    g_ListItemHighlight.active = 1;
    g_ListItemHighlight.mode = 0;
    g_ListItemHighlight.r = 0;
    g_ListItemHighlight.g = 128;
    g_ListItemHighlight.b = 0;
    g_ListItemHighlight.x = (local % 2) * 180 - 131;
    if (local & 1) {
        g_ListItemHighlight.x = (local % 2) * 180 - 115;
    } else {
        g_ListItemHighlight.x = (local % 2) * 180 - 127;
    }
    g_ListItemHighlight.y = (local / 2) * 14 - 76;
    g_ListItemHighlight.w = 180;
    g_ListItemHighlight.h = 14;
    if (GuideInputType(0) == 4) {
        GuideSetCursorPos(g_Cursor, g_ListItemHighlight.x + 416, (local / 2) * 14 + 37);
    }
    GuideUpdateWindow(&g_Window2);
    if ((g_Input1 & 0x40) || GuideHitTestBack()) {
        g_MonsterState = 127;
        g_MonsterSubstate = 2;
        g_Input1 |= 0x8A0;
        GuideCloseIfOpen();
    } else if (hit == 0) {
        g_MonsterSubstate = g_MonsterState;
        g_MonsterState = 103;
    }
}
