//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include <libgs.h>
#include "monster.h"

typedef struct {
    s32 active;
    GuideBorder border;
} GuideHighlightBorder;

typedef struct {
    u8 unknown00[224];
    s16 hidden;
    u8 unknownE2[26];
    void (*update)(void*, s32);
    void (*reset)(void*, s32);
} GuidePageIcon;

s32 g_MonsterPage;
s32 g_MonsterSort;
s32 g_AreaPage;
s32 g_MonsterState;
s32 g_MonsterDetailWait;

extern GuideHighlightBorder g_MenuHighlight;
extern GuideHighlightBorder g_ListHighlight[];
extern GsOT g_OrderingTables[2];
extern s32 g_Buffer;
extern GuideWindow g_Window0;
extern GuideWindow g_Window1;
extern GuideWindow g_Window2;
extern GuideWindow g_Window4;
extern s16 g_MenuSelection;

void GuideDrawBorder(GuideBorder* border, GsOT* table, s32 depth);
void GuideDrawWindow(GuideWindow* window);
void GuideDrawSprites(void);

s32 GuideCanCancelMonster(void) {
    if (g_MonsterDetailWait != 0 || g_MonsterState != 0) {
        return 0;
    }
    g_MonsterDetailWait = 0;
    GuideCloseIfOpen();
    GuidePlayProgram13();
    return 1;
}

void GuideDrawMonsterWindows(void) {
    s32 i;

    if (g_MenuHighlight.active != 0) {
        GuideDrawBorder(&g_MenuHighlight.border, &g_OrderingTables[g_Buffer], 5);
    }
    for (i = 0; i < 3; i++) {
        if (g_ListHighlight[i].active != 0) {
            GuideDrawBorder(&g_ListHighlight[i].border, &g_OrderingTables[g_Buffer], 4);
        }
    }
    GuideDrawWindow(&g_Window0);
    GuideDrawWindow(&g_Window1);
    GuideDrawWindow(&g_Window2);
    GuideDrawWindow(&g_Window4);
    GuideDrawSprites();
}

void GuideUpdatePrevPageIcon(GuideListEntry* entry, GuidePageIcon* item) {
    if (g_MonsterState == 3 && g_MenuSelection == 2 && g_MonsterSort != 0) {
        if (g_MonsterPage != 0) {
            item->hidden = 0;
            item->update(item, 1);
        } else {
            item->hidden = 1;
        }
    } else if (g_MonsterState == 2 && g_MonsterSort == 0 && g_AreaPage != 0) {
        item->hidden = 0;
        item->update(item, 1);
    } else {
        item->hidden = 1;
    }
}

void GuideUpdateNextPageIcon(GuideListEntry* entry, GuidePageIcon* item) {
    if (g_MonsterState == 3 && g_MenuSelection == 2 && g_MonsterSort != 0) {
        if (g_MonsterPage < 14) {
            item->hidden = 0;
            item->update(item, 1);
        } else {
            item->hidden = 1;
        }
    } else if (g_MonsterState == 2 && g_MonsterSort == 0 && g_AreaPage < 3) {
        item->hidden = 0;
        item->update(item, 1);
    } else {
        item->hidden = 1;
    }
}
