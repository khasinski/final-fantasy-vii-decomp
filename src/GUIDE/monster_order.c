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

s32 g_MonsterSort;
s32 g_MonsterReverse;
s32 g_MonsterArea;
s32 g_AreaPage;
s32 g_MonsterState;
s32 g_MonsterSubstate;
s32 g_MonsterPad;
s32 g_SavedCursorX;
s32 g_SavedCursorY;

extern GuideWindow g_Window2;
extern GuideWindow g_Window4;
extern u16 g_Input1;
extern GuideHighlightBox g_SubHighlight;
extern GuideCursor g_Cursor[];

void GuideUpdateWindow(GuideWindow* window);
void GuidePlayProgram10(void);
s32 GuideHitTestBack(void);
s32 GuideUpdateOrderInput(void);
s32 GuideUpdateAreaInput(void);
s32 GuideInputType(s32 port);
void GuideSetCursorPos(void* cursor, s32 x, s32 y);

void GuideUpdateMonsterOrder(void) {
    char unused[132];
    s32 prevReverse = g_MonsterReverse;
    s32 prevArea = g_MonsterArea;
    s32 prevPage = g_AreaPage;
    s32 hit;

    if (g_MonsterSort != 0) {
        hit = GuideUpdateOrderInput();
    } else {
        hit = GuideUpdateAreaInput();
    }
    if (g_Input1 == 0x40 || GuideHitTestBack()) {
        g_MonsterState = 127;
        g_MonsterSubstate = 1;
        g_Input1 |= 0x8A0;
        return;
    }
    if ((g_MonsterPad & 0x8A0) || hit == 0) {
        g_MonsterState = 102;
        return;
    }
    switch (g_MonsterSort) {
    case 0:
        if ((g_Cursor[0].x >= 141 && g_Cursor[0].y >= 10 && g_Cursor[0].x < 190 && g_Cursor[0].y < 22 &&
             (g_Input1 & 0x8A0)) ||
            g_Input1 == 4) {
            if (g_AreaPage != 0) {
                g_MonsterState = 511;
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
            if (g_AreaPage < 3) {
                g_MonsterState = 511;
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
        if (g_Input1 == 0x1000) {
            if (g_AreaPage * 20 + 1 < g_MonsterArea) {
                g_MonsterArea -= 2;
            }
        }
        if (g_Input1 == 0x4000) {
            if (g_MonsterArea < (g_AreaPage + 1) * 20 - 2 && g_MonsterArea < 73) {
                g_MonsterArea += 2;
            }
        }
        if (g_Input1 == 0x8000) {
            if (g_MonsterArea & 1) {
                g_MonsterArea--;
            }
        }
        if (g_Input1 == 0x2000) {
            if (!(g_MonsterArea & 1) && g_MonsterArea < 74) {
                g_MonsterArea++;
            }
        }
        if (prevArea != g_MonsterArea && prevPage == g_AreaPage) {
            GuidePlayProgram10();
        }
        prevReverse = g_MonsterArea % 20;
        g_SubHighlight.x = (prevReverse % 2) * 180 - 131;
        if (prevReverse & 1) {
            g_SubHighlight.x = (prevReverse % 2) * 180 - 115;
        } else {
            g_SubHighlight.x = (prevReverse % 2) * 180 - 127;
        }
        g_SubHighlight.y = (prevReverse / 2) * 14 - 76;
        g_SubHighlight.w = 180;
        GuideUpdateWindow(&g_Window4);
        if (GuideInputType(0) == 4) {
            GuideSetCursorPos(g_Cursor, g_SubHighlight.x + 416, (prevReverse / 2) * 14 + 38);
        }
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        if (g_Input1 == 0x2000) {
            if (g_MonsterReverse < 1) {
                g_MonsterReverse++;
            }
        }
        if (g_Input1 == 0x8000) {
            if (g_MonsterReverse != 0) {
                g_MonsterReverse--;
            }
        }
        if (prevReverse != g_MonsterReverse) {
            GuidePlayProgram10();
        }
        g_SubHighlight.y = -76;
        g_SubHighlight.w = 48;
        g_SubHighlight.x = g_MonsterReverse * 48 - 128;
        if (GuideInputType(0) == 4) {
            GuideSetCursorPos(g_Cursor, g_MonsterReverse * 48 + 160, 37);
        }
        break;
    }
    g_SubHighlight.active = 1;
    g_SubHighlight.mode = 0;
    g_SubHighlight.r = 0;
    g_SubHighlight.g = 128;
    g_SubHighlight.b = 0;
    g_SubHighlight.h = 14;
    GuideUpdateWindow(&g_Window2);
}
