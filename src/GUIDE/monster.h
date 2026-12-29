#ifndef GUIDE_MONSTER_H
#define GUIDE_MONSTER_H

#include "window.h"
#include <libgpu.h>

#define MONSTERS 296
#define AREAS 75

typedef struct {
    s32 active;
    GuideBorder border;
} GuideHighlightBox;

enum { HIGHLIGHT_LIST, HIGHLIGHT_SUBLIST, HIGHLIGHT_ITEM, HIGHLIGHT_COUNT };
extern GuideHighlightBox g_MenuHighlight;
extern GuideHighlightBox g_Highlights[HIGHLIGHT_COUNT];

typedef struct {
    s16 x, y;
} GuideCursorPoint;

typedef struct {
    s32 state;
    s16 x;
    s16 y;
    s16 hotX, hotY;
    s16 width, height;
    RECT bounds;
    u16 stepX, stepY;
    GuideCursorPoint* points; // where GuideUpdateCursor puts the cursor, by selection
    s32 pointCount;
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
    char treasure[64];
    char steal[64];
    char morph[32];
    char elements[128];  // lists with slashes
    char status[180];    // status immunities
    char attacks[3][40]; // commands available with Manipulate
    s32 areaCount;
    struct {
        s32 id;
    } areas[15];
} GuideMonster;

extern GuidePage g_MonsterDetailPage, g_HeroDetailPage, g_SummonDetailPage;

typedef struct {
    s16 pad00;
    s16 kind;
    s16 pad04;
    s16 pad06;
    s16 flags;
    s16 style;
    u32 attribute;
    u8 pad10[116];
} GuideSpriteSpec;

typedef struct {
    char name[32];
    char age[6];
    char height[8];
    char bloodType[6];
    char birthday[12];
    char birthplace[18];
    char weapon[16];
    char profile1[256];
    char profile2[64];
} GuideHero;

typedef struct {
    char name[22];
    char attack[22];
    char element[20];
    char mp[8];
    char power[12];
    char description[200];
} GuideSummon;

s32 GuideCreateSprite(GuideSpriteSpec* spec);
void GuideHideSprite(s16 sprite);
void GuideShowSprite(s16 sprite);
void GuideInitCursor(GuideCursor* cursor, s32 visible, s32 x, s32 y, s16 width, s16 height, s16 hotX, s16 hotY);
void GuideSetCursorStep(GuideCursor* cursor, s32 x, s32 y);
void GuideSetCursorBounds(GuideCursor* cursor, RECT bounds);
void GuideSetTriggerMask(u16 mask);
void GuideDrawWindow(GuideWindow* window);
void GuideDrawSprites(void);
void* memset(void* dst, s32 value, s32 size);
void GuideCloseIfOpen(void);
void GuidePlayProgram10(void);
void GuidePlayProgram11(void);
s32 GuideHitTestBack(void);
void GuideLoadMonsterData(void);
void GuideUpdateMonsterMenu(void);
void GuideUpdateHeroList(void);
void GuideUpdateSublist(void);
void GuideUpdateMonsterSort(void);
void GuideUpdateMonsterOrder(void);
void GuideUpdateMonsterList(void);
void GuideOpenMonsterSort(void);
void GuideOpenMonsterList(void);
void GuideListMonsters(void);
void GuideFormatAreaPage(s32 direction);
void GuideFormatMonsterPage(s32 direction);
void GuideFormatAreaMonsters(void);
s32 GuideUpdateSortInput(void);
s32 GuideInputType(s32 port);
void GuideSetCursorPos(GuideCursor* cursor, s32 x, s32 y);
void GuideUpdateCursor(GuideCursor* cursor, s32 selection);
void GuideInitSprites(s32 count);
void GuideFreeAllSprites(void);
void GuideFreeSprite(s16 sprite);
void GuideSetSpriteRect(s16 sprite, s16 x, s16 y, s16 w, s16 h);
void GuideSetSpriteColor(s16 sprite, u8 r, u8 g, u8 b, u16 mode);
void GuideSetSpriteSecondaryColor(s16 sprite, u8 r, u8 g, u8 b);
void GuideSetSpriteStyle(s16 sprite, s32 style);
s32 GuideSpriteState(s16 sprite);
s32 GuideSpriteRollingUp(s16 sprite);
void GuideDrawHelpShade(void);
void GuideSetMonsterHighlight(s32 row);
void GuidePlayDataProgram18(void);
void GuideMonsterFile(char* name, s32* offset, s32* size);
void GuideReadItemPicture(u8* dst);
s32 GuideUpdateMateriaColorInput(void);
s32 GuideUpdateWeaponHeroInput(void);
s32 GuideUpdateWeaponInput(void);
s32 GuideUpdateMateriaInput(void);
s32 GuideUpdateItemInput(void);
s32 GuideUpdateOrderInput(void);
s32 GuideUpdateAreaInput(void);
s32 rand(void);
char* strncpy(char* dst, const char* src, s32 size);
char* strcat(char* dst, const char* src);
s32 strlen(const char* s);
void GuideFormatMonsterDetail(s32 page);
void GuideUpdatePagedMonsters(void);
void GuideUpdateAreaMonsters(void);
void GuideFormatPageNumber(s32 page, s32 kind);
s32 GuideUpdateHeroInput(void);
s32 GuideUpdateSublistInput(void);
void GuidePollCursor(GuideCursor* cursor, s32 port);
void GuideUpdateTownSelect(void);
void GuidePlayProgram13(void);

s32 GuideUpdatePagedMonsterInput(void);
s32 GuideUpdateAreaMonsterInput(void);

#endif
