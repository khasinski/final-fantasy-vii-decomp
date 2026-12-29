//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include <libgs.h>
#include "monster.h"

typedef struct {
    s16 pad00;
    s16 kind;
    s16 pad04;
    s16 pad06;
    s16 x;
    s16 y;
    u32 flags;
    u8 pad10[116];
} GuideSpriteSpec;

typedef struct {
    u8 unknown00[224];
    s16 hidden;
    u8 unknownE2[26];
    void (*update)(void*, s32);
    void (*reset)(void*, s32);
} GuidePageIcon;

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

GuideHero* g_HeroData;
s32 g_MonsterCursor;
s32 g_HeroCursor;
s32 g_PrevCursorX;
s32 g_PrevCursorY;
s32 g_DetailPage;
s32 g_MonsterPad;
s32 g_DetailHidden;
s32 g_MonsterDetailWait;
s32 g_DetailState;
s32 g_DetailAction;

extern u8 g_FileOpen;
extern s16 g_MonsterList[MONSTERS];
extern GuideArchiveEntry g_MonsterGroupOffsets[];
extern GuideArchiveEntry g_MonsterImages[];
extern GuideArchiveEntry g_HeroEntries[];
extern char g_MonsterArchiveName[];
extern char g_HeroArchiveName[];
extern char g_NameLabel[];
extern char g_MonsterTextBuf[1024];
extern GuideLine g_HeroDetailScript[];
extern GuideLine g_HeroPageScript[];
extern u8 g_PreviewBuf[];
extern GuideCursor g_Cursor[];
extern s16 g_Sprites[];
extern u16 g_Input1;
extern u16 g_PageFlags;
extern GuideWindow g_Window3;
extern GuideWindow g_Window4;

void GuideFormatMonsterDetail(s32 page);
void GuideSetCursorBounds(void* cursor, RECT bounds);
void GuideHideSprite(s16 sprite);
void GuideShowSprite(s16 sprite);
s16 GuideCreateSprite(GuideSpriteSpec* spec);
void GuideSetTriggerMask(u16 mask);
void GuideGoBack(void);
void GuideDrawWindow(GuideWindow* window);
void GuideDrawSprites(void);

void GuidePrepareMonsterDetail(GuidePage* page, s32 step) {
    s16 group;
    u32 baseOffset;

    if (step == -1) {
        switch (g_FileOpen) {
        case 1:
            GuideWaitRead(0);
            break;
        case 2:
            break;
        case 0:
        default:
            group = g_MonsterList[g_MonsterCursor] / 10;
            baseOffset = g_MonsterGroupOffsets[group].offset;
            GuideOpenArchive(g_MonsterArchiveName);
            GuideSeekFile(baseOffset + g_MonsterImages[g_MonsterList[g_MonsterCursor]].offset);
            GuideReadArchiveSync(g_PreviewBuf, g_MonsterImages[g_MonsterList[g_MonsterCursor]].size);
            break;
        }
        GuideCloseFile();
        g_FileOpen = 3;
    }
    GuideDrawTownFade(g_PreviewBuf, 512, 0, 0, 480);
}

void GuideEnterMonsterDetail(GuidePage* page, s32 step) {
    GuideSpriteSpec spec;
    RECT bounds = {20, 14, 454, 210};

    if (step == -1) {
        GuideSetCursorBounds(g_Cursor, bounds);
        GuideFormatMonsterDetail(0);
        GuideHideSprite(g_Sprites[0]);
        GuideHideSprite(g_Sprites[1]);
        GuideHideSprite(g_Sprites[2]);
        GuideHideSprite(g_Sprites[4]);
        memset(&spec, 0, sizeof(spec));
        spec.x = 16;
        spec.y = 1;
        spec.flags = 0x40000000;
        spec.kind = 5;
        g_Sprites[3] = GuideCreateSprite(&spec);
        GuideSetSpriteRect(g_Sprites[3], 16, 150, 480, 56);
        GuideSetSpriteColor(g_Sprites[3], 0, 0, 255, 8);
    } else {
        GuideCloseIfOpen();
    }
    g_DetailPage = 0;
    g_DetailHidden = 0;
    g_DetailState = 0;
    GuideSetTriggerMask(0);
}

void GuideUpdateMonsterDetail(void) {
    g_MonsterPad = g_Input1;
    if (GuideInputType(0) == 1) {
        g_PageFlags = 1;
        GuideEnableCursor(g_Cursor, 1);
    } else {
        g_PageFlags = 0;
    }
    switch (g_DetailState) {
    case 0:
        if (g_Input1 == 0x10) {
            g_DetailState = 99;
            g_DetailAction = 0;
        }
        if (g_Input1 & 0x8A0) {
            if ((u16)g_Cursor[0].x >= 466 && (u16)g_Cursor[0].x <= 474 && (u16)g_Cursor[0].y >= 206 &&
                (u16)g_Cursor[0].y <= 216) {
                if (g_DetailHidden != 0) {
                    g_DetailState = 99;
                    g_DetailAction = 2;
                    break;
                }
                if (g_MonsterPad == 0) {
                    g_DetailState = 99;
                    g_DetailAction = 1;
                    break;
                }
            }
            if (g_DetailHidden != 0) {
                g_DetailState = 99;
                g_DetailAction = 2;
            } else {
                if (g_DetailPage < 4) {
                    g_DetailPage++;
                } else {
                    g_DetailPage = 0;
                }
                g_DetailState = 99;
                g_DetailAction = 3;
            }
        } else if (g_Input1 & 0x40) {
            GuideCloseWindow(&g_Window3);
            GuideCloseWindow(&g_Window4);
            GuideFreeSprite(g_Sprites[3]);
            GuideShowSprite(g_Sprites[0]);
            GuideShowSprite(g_Sprites[1]);
            GuideShowSprite(g_Sprites[2]);
            GuideShowSprite(g_Sprites[4]);
            GuidePlayProgram13();
            g_Cursor[0].x = g_PrevCursorX;
            g_Cursor[0].y = g_PrevCursorY;
            GuideGoBack();
            GuideSetTriggerMask(0x40);
        }
        break;
    case 99:
        if (g_MonsterDetailWait == 8 || GuideInputType(0) == 4) {
            switch (g_DetailAction) {
            case 0:
                g_DetailHidden ^= 1;
                break;
            case 1:
                g_DetailHidden = 1;
                break;
            case 2:
                g_DetailHidden = 0;
                break;
            case 3:
                GuideFormatMonsterDetail(g_DetailPage);
                break;
            }
            g_DetailState = 0;
            g_MonsterDetailWait = 0;
            GuidePlayProgram11();
        } else {
            g_MonsterDetailWait++;
        }
        break;
    }
    GuideUpdateWindow(&g_Window3);
    GuideUpdateWindow(&g_Window4);
}

void GuideDrawMonsterDetail(void) {
    if (g_DetailHidden == 0) {
        GuideDrawWindow(&g_Window3);
        GuideDrawWindow(&g_Window4);
        GuideDrawSprites();
    }
}

void GuideUpdateDetailIcon(GuideListEntry* entry, GuidePageIcon* item) {
    if (g_DetailHidden == 0) {
        item->hidden = 0;
        item->update(item, 1);
    } else {
        item->hidden = 1;
    }
}

void GuideUpdateHeroIcon(GuideListEntry* entry, GuidePageIcon* item) {
    if (g_DetailHidden == 0 && g_HeroCursor != 9) {
        item->hidden = 0;
        if (g_DetailState != 64) {
            item->reset(item, 0);
        } else {
            item->update(item, 0);
        }
    } else {
        item->hidden = 1;
        item->reset(item, 0);
    }
}

s32 GuideHitTestHeroToggle(void) {
    if (g_Cursor[0].x >= 431 && g_Cursor[0].y >= 105 && g_Cursor[0].x < 472 && g_Cursor[0].y < 128) {
        return 1;
    }
    return 0;
}

void GuideFormatHeroDetail(s32 page) {
    char unused[184];

    GuideOpenWindow(&g_Window3, g_HeroDetailScript);
    GuideResetWindow(&g_Window3);
    memset(g_MonsterTextBuf, 0, 1024);
    switch (page) {
    case 0:
        strcat(g_MonsterTextBuf, g_NameLabel);
        strcat(g_MonsterTextBuf, g_HeroData[g_HeroCursor].name);
        strcat(g_MonsterTextBuf, "~f\x0f　年齢　");
        strcat(g_MonsterTextBuf, g_HeroData[g_HeroCursor].age);
        strcat(g_MonsterTextBuf, "歳　\n身長　");
        strcat(g_MonsterTextBuf, g_HeroData[g_HeroCursor].height);
        strcat(g_MonsterTextBuf, "ｃｍ　血液型　");
        strcat(g_MonsterTextBuf, g_HeroData[g_HeroCursor].bloodType);
        strcat(g_MonsterTextBuf, "型　誕生日　");
        strcat(g_MonsterTextBuf, g_HeroData[g_HeroCursor].birthday);
        strcat(g_MonsterTextBuf, "　\n出身地　　");
        strcat(g_MonsterTextBuf, g_HeroData[g_HeroCursor].birthplace);
        strcat(g_MonsterTextBuf, "　\n使用武器　");
        strcat(g_MonsterTextBuf, g_HeroData[g_HeroCursor].weapon);
        break;
    case 1:
        strcat(g_MonsterTextBuf, g_HeroData[g_HeroCursor].profile1);
        break;
    case 2:
        strcat(g_MonsterTextBuf, g_HeroData[g_HeroCursor].profile2);
        break;
    }
    GuideCloseWindow(&g_Window4);
    GuideOpenWindow(&g_Window4, g_HeroPageScript);
    GuideResetWindow(&g_Window4);
    GuideFormatPageNumber(page, 4);
}

void GuidePrepareHeroDetail(GuidePage* page, s32 step) {
    if (step == -1) {
        switch (g_FileOpen) {
        case 1:
            GuideWaitRead(0);
            break;
        case 2:
            break;
        case 0:
        default:
            GuideOpenArchive(g_HeroArchiveName);
            GuideSeekFile(g_HeroEntries[g_HeroCursor].offset);
            GuideReadArchiveSync(g_PreviewBuf, g_HeroEntries[g_HeroCursor].size);
            break;
        }
        GuideCloseFile();
        g_FileOpen = 3;
    }
    GuideDrawTownFade(g_PreviewBuf, 512, 0, 0, 480);
}

void GuideEnterHeroDetail(GuidePage* page, s32 step) {
    GuideSpriteSpec spec;
    RECT bounds = {20, 14, 454, 210};

    if (step == -1) {
        GuideSetCursorBounds(g_Cursor, bounds);
        GuideHideSprite(g_Sprites[0]);
        GuideHideSprite(g_Sprites[1]);
        GuideHideSprite(g_Sprites[2]);
        GuideHideSprite(g_Sprites[4]);
        GuideFormatHeroDetail(0);
        memset(&spec, 0, sizeof(spec));
        spec.x = 16;
        spec.y = 1;
        spec.flags = 0x40000000;
        spec.kind = 5;
        g_Sprites[3] = GuideCreateSprite(&spec);
        GuideSetSpriteRect(g_Sprites[3], 16, 150, 480, 56);
        GuideSetSpriteColor(g_Sprites[3], 0, 0, 255, 8);
    }
    GuideDrawTownFade(g_PreviewBuf, 512, 0, 0, 480);
    g_DetailHidden = 0;
    g_DetailPage = 0;
    g_DetailState = 0;
    GuideSetTriggerMask(0);
}
