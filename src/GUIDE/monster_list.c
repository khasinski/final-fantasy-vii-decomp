//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "monster.h"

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
extern u8 g_FileOpen;
extern s16 g_MonsterList[MONSTERS];
extern GuideArchiveEntry g_MonsterGroupOffsets[];
extern GuideArchiveEntry g_MonsterImages[];
extern u8 g_PreviewBuf[];

void GuideUpdatePagedMonsters(void) {
    // Both preview loaders reserve this space before the saved registers.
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
    if (g_FileOpen == 0) {
        group = g_MonsterList[g_MonsterCursor] / 10;
        baseOffset = g_MonsterGroupOffsets[group].offset;
        GuideOpenArchive("NPK_MON.NPK");
        GuideSeekFile(baseOffset + g_MonsterImages[g_MonsterList[g_MonsterCursor]].offset);
        GuideReadArchive(g_PreviewBuf, g_MonsterImages[g_MonsterList[g_MonsterCursor]].size);
        g_FileOpen = 1;
    }
    g_Highlights[HIGHLIGHT_ITEM].border.attribute = 0;
    g_Highlights[HIGHLIGHT_ITEM].border.r = 0;
    g_Highlights[HIGHLIGHT_ITEM].border.b = 0;
    g_Highlights[HIGHLIGHT_ITEM].active = 1;
    g_Highlights[HIGHLIGHT_ITEM].border.g = 128;
    local = g_MonsterCursor % 20;
    g_Highlights[HIGHLIGHT_ITEM].border.x = (local % 2) * 180 - 131;
    if (local & 1) {
        g_Highlights[HIGHLIGHT_ITEM].border.x = (local % 2) * 180 - 115;
    } else {
        g_Highlights[HIGHLIGHT_ITEM].border.x = (local % 2) * 180 - 127;
    }
    g_Highlights[HIGHLIGHT_ITEM].border.y = (local / 2) * 14 - 76;
    g_Highlights[HIGHLIGHT_ITEM].border.width = 180;
    g_Highlights[HIGHLIGHT_ITEM].border.height = 14;
    if (GuideInputType(0) == 4) {
        GuideSetCursorPos(g_Cursor, g_Highlights[HIGHLIGHT_ITEM].border.x + 416, (local / 2) * 14 + 37);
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
    // Both preview loaders reserve this space before the saved registers.
    char unused[152];
    s32 prev = g_MonsterScroll;
    s32 hit = GuideUpdateAreaMonsterInput();
    s32 local;
    s16 group;
    u32 baseOffset;

    if ((g_Cursor[0].x >= 122 && g_Cursor[0].y >= 44 && g_Cursor[0].x < 484 && g_Cursor[0].y < 185 && hit == 0) ||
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
    if (g_FileOpen == 0) {
        g_MonsterCursor = g_MonsterScroll;
        group = g_MonsterList[g_MonsterScroll] / 10;
        baseOffset = g_MonsterGroupOffsets[group].offset;
        GuideOpenArchive("NPK_MON.NPK");
        GuideSeekFile(baseOffset + g_MonsterImages[g_MonsterList[g_MonsterCursor]].offset);
        GuideReadArchive(g_PreviewBuf, g_MonsterImages[g_MonsterList[g_MonsterCursor]].size);
        g_FileOpen = 1;
    }
    local = g_MonsterScroll;
    g_Highlights[HIGHLIGHT_ITEM].active = 1;
    g_Highlights[HIGHLIGHT_ITEM].border.attribute = 0;
    g_Highlights[HIGHLIGHT_ITEM].border.r = 0;
    g_Highlights[HIGHLIGHT_ITEM].border.g = 128;
    g_Highlights[HIGHLIGHT_ITEM].border.b = 0;
    g_Highlights[HIGHLIGHT_ITEM].border.x = (local % 2) * 180 - 131;
    if (local & 1) {
        g_Highlights[HIGHLIGHT_ITEM].border.x = (local % 2) * 180 - 115;
    } else {
        g_Highlights[HIGHLIGHT_ITEM].border.x = (local % 2) * 180 - 127;
    }
    g_Highlights[HIGHLIGHT_ITEM].border.y = (local / 2) * 14 - 76;
    g_Highlights[HIGHLIGHT_ITEM].border.width = 180;
    g_Highlights[HIGHLIGHT_ITEM].border.height = 14;
    if (GuideInputType(0) == 4) {
        GuideSetCursorPos(g_Cursor, g_Highlights[HIGHLIGHT_ITEM].border.x + 416, (local / 2) * 14 + 37);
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
