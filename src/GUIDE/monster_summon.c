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
    char name[22];
    char attack[22];
    char element[20];
    char mp[8];
    char power[12];
    char description[200];
} GuideSummon;

GuideSummon* g_SublistData;
s32 g_SublistCursor;
s32 g_DetailPage;
s32 g_DetailHidden;
s32 g_MonsterDetailWait;
s32 g_DetailState;

extern u8 g_FileOpen;
extern char g_NameLabel[];
extern char g_MonsterTextBuf[1024];
extern GuideLine g_HeroDetailScript[];
extern GuideLine g_HeroPageScript[];
extern GuideArchiveEntry g_SublistEntries[];
extern char g_SublistArchives[][32];
extern u8 g_PreviewBuf[];
extern GuideCursor g_Cursor[];
extern RECT g_DetailCursorBounds;
extern s16 g_Sprites[];
extern GuideWindow g_Window3;
extern GuideWindow g_Window4;

void GuideSetCursorBounds(void* cursor, RECT bounds);
void GuideHideSprite(s16 sprite);
s16 GuideCreateSprite(GuideSpriteSpec* spec);
void GuideSetTriggerMask(u16 mask);

void GuideFormatSummonDetail(s32 page) {
    char unused[184];

    GuideOpenWindow(&g_Window3, g_HeroDetailScript);
    GuideResetWindow(&g_Window3);
    memset(g_MonsterTextBuf, 0, 1024);
    switch (page) {
    case 0:
        strcat(g_MonsterTextBuf, g_NameLabel);
        strcat(g_MonsterTextBuf, g_SublistData[g_SublistCursor].name);
        strcat(g_MonsterTextBuf, "~f\x0f\n技名　");
        strcat(g_MonsterTextBuf, g_SublistData[g_SublistCursor].attack);
        strcat(g_MonsterTextBuf, "\n属性　");
        strcat(g_MonsterTextBuf, g_SublistData[g_SublistCursor].element);
        strcat(g_MonsterTextBuf, "\n消費ＭＰ　");
        strcat(g_MonsterTextBuf, g_SublistData[g_SublistCursor].mp);
        strcat(g_MonsterTextBuf, "　基本攻撃力　");
        strcat(g_MonsterTextBuf, g_SublistData[g_SublistCursor].power);
        break;
    case 1:
        strcat(g_MonsterTextBuf, g_SublistData[g_SublistCursor].description);
        break;
    }
    GuideCloseWindow(&g_Window4);
    GuideOpenWindow(&g_Window4, g_HeroPageScript);
    GuideResetWindow(&g_Window4);
    GuideFormatPageNumber(page, 4);
}

void GuidePrepareSummonDetail(GuidePage* page, s32 step) {
    if (step == -1) {
        switch (g_FileOpen) {
        case 1:
            GuideWaitRead(0);
            break;
        case 2:
            break;
        case 0:
        default:
            GuideOpenArchive(g_SublistArchives[g_SublistCursor / 9]);
            GuideSeekFile(g_SublistEntries[g_SublistCursor].offset);
            GuideReadArchive(g_PreviewBuf, g_SublistEntries[g_SublistCursor].size);
            break;
        }
        GuideCloseFile();
        g_FileOpen = 3;
    }
    GuideDrawTownFade(g_PreviewBuf, 512, 0, 0, 480);
}

void GuideEnterSummonDetail(GuidePage* page, s32 step) {
    GuideSpriteSpec spec;
    RECT bounds = g_DetailCursorBounds;

    if (step == -1) {
        GuideSetCursorBounds(g_Cursor, bounds);
        GuideHideSprite(g_Sprites[0]);
        GuideHideSprite(g_Sprites[1]);
        GuideHideSprite(g_Sprites[2]);
        GuideHideSprite(g_Sprites[4]);
        GuideFormatSummonDetail(0);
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
    g_DetailState = 0;
    g_MonsterDetailWait = 0;
    g_DetailHidden = 0;
    g_DetailPage = 0;
    GuideSetTriggerMask(0);
}
