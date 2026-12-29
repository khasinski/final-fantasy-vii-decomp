#ifndef GUIDE_MONSTER_H
#define GUIDE_MONSTER_H

#include "window.h"

#define MONSTERS 296
#define AREAS 75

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

void* memset(void* dst, s32 value, s32 size);
void GuideCloseIfOpen(void);
void GuidePlayProgram10(void);
void GuidePlayProgram11(void);
s32 GuideHitTestBack(void);
void GuideListMonsters(void);
void GuideFormatAreaPage(s32 direction);
void GuideFormatMonsterPage(s32 direction);
void GuideFormatAreaMonsters(void);
s32 GuideUpdateSortInput(void);
s32 GuideInputType(s32 port);
void GuideSetCursorPos(void* cursor, s32 x, s32 y);
void GuideUpdateCursor(void* cursor, s32 selection);
void GuideFreeSprite(s16 sprite);
void GuideSetSpriteRect(s16 sprite, s32 x, s32 y, s32 w, s32 h);
void GuideSetSpriteColor(s16 sprite, s32 r, s32 g, s32 b, s32 alpha);
s32 GuideUpdateOrderInput(void);
s32 GuideUpdateAreaInput(void);
char* strcat(char* dst, const char* src);
s32 strlen(const char* s);
void GuideFormatPageNumber(s32 page, s32 kind);
s32 GuideUpdateHeroInput(void);
s32 GuideUpdateSublistInput(void);
void GuideEnableCursor(void* cursor, s32 enable);
void GuideUpdateTownSelect(void);
void GuideDrawTownFade(void* buf, s32 w, s32 x, s32 y, s32 h);
void GuidePlayProgram13(void);

s32 GuideUpdatePagedMonsterInput(void);
s32 GuideUpdateAreaMonsterInput(void);

#endif
