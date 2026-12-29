//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "map.h"
#include "audio.h"

// The pages of the items: the lists, the pictures and the picture of an item found in a town. Weapons are divided by
// hero and materia by colour, the other kinds have pages of twenty names. All lists have two columns.

#define HEROES 10
#define COLORS 5
#define PAGE_ITEMS 20
#define COLUMN_WIDTH 161
#define ROW_HEIGHT 14

enum { ITEM_WEAPON, ITEM_ARMOR, ITEM_ACCESSORY, ITEM_MATERIA, ITEM_OTHER, ITEM_KINDS };
enum { MATERIA_MAGIC, MATERIA_SUPPORT, MATERIA_COMMAND, MATERIA_INDEPENDENT, MATERIA_SUMMON };
enum { CLOUD, TIFA, BARRET, RED_XIII, AERITH, CID, YUFFIE, CAIT_SITH, VINCENT, SEPHIROTH };
enum { STATE_CONFIRM = 99, STATE_BACK = 127, STATE_TURN_PAGE = 255 };

s32 g_WeaponHero = CLOUD;
s32 g_MateriaColor = MATERIA_MAGIC;

s32 g_MonsterCursorX;
s32 g_MonsterCursorY;
s32 g_MonsterInput;
s32 g_MonsterPageState;
s32 g_MonsterNextState;
s32 g_MonsterWait;
s32 g_MonsterDelay;
s32 g_ItemCursorX;
s32 g_ItemCursorY;
s32 g_PictureDelay;
s32 g_PictureState;
s32 g_PictureDirection;
s32 g_PictureTurned; // the next picture was read ahead to its own buffer
s32 g_MonsterIndex;
s32 g_MonsterClass;
s32 g_TownIndex;
s32 g_TownChoiceCursor;

extern s16 g_ItemKind;
extern s32 g_WeaponSelection[HEROES], g_WeaponCount[HEROES];
extern s32 g_ItemSelection[ITEM_KINDS], g_ItemCount[ITEM_KINDS];
extern s32 g_MateriaSelection[COLORS], g_MateriaCount[COLORS];
extern char g_CloudWeapons[], g_TifaWeapons[], g_BarretWeapons[], g_RedWeapons[], g_AerithWeapons[], g_CidWeapons[],
    g_YuffieWeapons[], g_CaitWeapons[], g_VincentWeapons[], g_SephirothWeapons[];
extern char g_MagicMateria[], g_SupportMateria[], g_CommandMateria[], g_IndependentMateria[], g_SummonMateria[];
extern char g_ArmorNames[][26], g_AccessoryNames[][26], g_OtherItemNames[][26];
extern char g_MateriaText[];
extern u8 g_HeroText[];
extern void* g_WindowTextPtr;
extern char g_MonsterTextBuf[1024];
extern char g_MonsterPageNumber[];
extern GuideList g_HeroWindowScript[], g_PageWindowScript[];
extern GuideWindow g_Window1, g_Window2, g_Window3;
extern GuideCursor g_Cursor[];
extern s16 g_ListSprite[];
extern GuideHighlightBox g_ListHighlight, g_SubHighlight;
extern GuideAudioFiles g_ItemBank;
extern u16 g_Input1;
extern u8 g_FileOpen;
extern u8 g_PreviewBuf[];
extern s16 g_GuideAudioState;

extern s16 g_Sprites[], g_GuideSequence;
extern u16 g_PageFlags;
extern RECT g_ZoomRect;
extern GuideArchiveEntry g_WeaponGroups[], g_ArmorGroups[], g_AccessoryGroups[], g_OtherItemGroups[];
extern GuideArchiveEntry g_WeaponPictures[], g_ArmorPictures[], g_AccessoryPictures[], g_OtherItemPictures[],
    g_MateriaPictures[];
extern u8 g_BankBody[], g_AlternateBody[];
extern char g_RandomBgPath[];
extern u8 g_DeferBodyRead;
extern GuideCallback g_OnMonsterBankReady;
extern GuidePage g_RideMenuPage, g_ItemPicturePage, g_TownPage;
extern GuidePageLink g_ItemPictureLinks[2], g_TownLink;
extern GuideTransitionOps g_GrowWipe;
extern GuideList g_ItemTitleScript, g_ItemKindScript;
extern GuideWindow g_Window0, g_Window4;
extern GuideCursorPoint g_ItemKindPoints[];
extern GuideMap g_TownTable[];
extern s32 g_SelectedTown, g_TownChoiceCount;
extern GuideTownChoice g_TownChoices[];
extern char* g_ShopHeadings[];
extern char* g_FloorNames[];

typedef struct {
    s32 active;
    GuideBorder border;
} GuideHighlightBorder;

extern GuideHighlightBorder g_MenuHighlight, g_Highlights[3];

s32 rand(void);
char* strncpy(char* dst, const char* src, s32 size);
s32 GuideUpdateTownChoiceInput(void);
void GuideDrawHelpShade(void);
void GuideSetMonsterHighlight(s32 row);
void GuidePlayDataProgram18(void);
void GuideReadItemPicture(u8* dst);
s32 GuideUpdateMateriaColorInput(void);
s32 GuideUpdateWeaponHeroInput(void);
s32 GuideUpdateWeaponInput(void);
s32 GuideUpdateMateriaInput(void);
s32 GuideUpdateItemInput(void);

void GuideFormatItemPageNumber(s32 page, s32 kind) {
    s32 places[] = {10, 1};
    s32 i, digit, value;
    s32* place;
    char* out;
    s32 zero;

    i = 0;
    page++;
    zero = '0';
    out = g_MonsterPageNumber;
    place = places;
    do {
        page -= *place;
        if (page < 0) {
            *out = zero;
            page += *place;
        } else {
            digit = 0;
            do {
                value = *place;
                page -= value;
                value = digit + 1; // One variable for both keeps the reload of the place value in the loop.
                digit = value;
            } while (page >= 0);
            *out = digit + '0';
            page += *place;
        }
        out++;
        i++;
        place++;
    } while (i < 2);
    g_MonsterPageNumber[i++] = '/';
    g_MonsterPageNumber[i++] = '0';
    switch (kind) {
    case 1:
        g_MonsterPageNumber[i++] = '2';
        break;
    case 2:
        g_MonsterPageNumber[i++] = '7';
        break;
    case 3:
        g_MonsterPageNumber[i++] = '4';
        break;
    }
    g_MonsterPageNumber[i] = 0;
}

void GuideFormatItemPage(s32 kind, s32 select) {
    s32 i, first, pages;

    pages = 1;
    GuideCloseWindow(&g_Window2);
    GuideOpenWindow(&g_Window2, g_HeroWindowScript);
    GuideResetWindow(&g_Window2);
    memset(g_MonsterTextBuf, 0, sizeof(g_MonsterTextBuf));
    if (g_ItemSelection[g_ItemKind] >= g_ItemCount[g_ItemKind]) {
        g_ItemSelection[g_ItemKind] = g_ItemCount[g_ItemKind] - 1;
    }
    first = g_ItemSelection[kind] / PAGE_ITEMS * PAGE_ITEMS;
    for (i = 0; i < PAGE_ITEMS; i++) {
        if (first + i >= g_ItemCount[kind]) {
            break;
        }
        switch (kind) {
        case ITEM_ARMOR:
            strcat(g_MonsterTextBuf, g_ArmorNames[first + i]);
            break;
        case ITEM_ACCESSORY:
            strcat(g_MonsterTextBuf, g_AccessoryNames[first + i]);
            break;
        case ITEM_OTHER:
            strcat(g_MonsterTextBuf, g_OtherItemNames[first + i]);
            pages = 2;
            break;
        }
        if (i % 2 && i < PAGE_ITEMS - 1) {
            strcat(g_MonsterTextBuf, "　\n");
        }
    }
    g_WindowTextPtr = g_MonsterTextBuf;
    GuideCloseWindow(&g_Window3);
    GuideOpenWindow(&g_Window3, g_PageWindowScript);
    GuideResetWindow(&g_Window3);
    GuideFormatItemPageNumber(g_ItemSelection[kind] / PAGE_ITEMS, pages);
    if (select) {
        g_ItemSelection[kind] = first;
    }
}

#define CREATE_LIST_SPRITE(sprite)                                                                                     \
    memset(&spec, 0, sizeof(spec));                                                                                    \
    spec.flags = 16;                                                                                                   \
    spec.style = 1;                                                                                                    \
    spec.kind = 5;                                                                                                     \
    sprite = GuideCreateSprite(&spec)

void GuideOpenItemList(void) {
    GuideSpriteSpec spec;

    g_MonsterPageState = 1;
    g_Cursor[0].state = 0;
    GuideOpenWindow(&g_Window2, g_HeroWindowScript);
    GuideResetWindow(&g_Window2);
    CREATE_LIST_SPRITE(g_ListSprite[0]);
    switch (g_ItemKind) {
    case ITEM_WEAPON:
        g_WindowTextPtr = g_HeroText;
        GuideSetSpriteRect(g_ListSprite[0], 128, 44, 160, 140);
        GuideSetSpriteColor(g_ListSprite[0], 0, 0, 255, 8);
        break;
    case ITEM_ARMOR:
    case ITEM_ACCESSORY:
    case ITEM_OTHER:
        GuideFormatItemPage(g_ItemKind, 1);
        GuideSetSpriteRect(g_ListSprite[0], 128, 44, 320, 140);
        GuideSetSpriteColor(g_ListSprite[0], 0, 0, 255, 8);
        break;
    case ITEM_MATERIA:
        g_WindowTextPtr = g_MateriaText;
        GuideSetSpriteRect(g_ListSprite[0], 128, 44, 160, 70);
        GuideSetSpriteColor(g_ListSprite[0], 0, 0, 255, 8);
        break;
    }
    GuidePlayProgram11();
}

void GuideUpdateItemKind(void) {
    s32 selection;

    GuideUpdateWindow(&g_Window1);
    selection = GuideWindowResult(&g_Window1);
    if (selection != -1) {
        GuideUpdateCursor(g_Cursor, selection);
        if (selection != g_ItemKind) {
            GuidePlayProgram10();
        }
        g_ItemKind = selection;
        if (g_Input1 & 0x8A0) {
            g_MonsterPageState = STATE_CONFIRM;
            g_MonsterNextState = 1;
        }
    }
}

void GuideOpenMateriaList(void) {
    GuideSpriteSpec spec;

    g_MonsterPageState = 2;
    g_ListHighlight.active = 0;
    GuideHideSprite(g_ListSprite[0]);
    CREATE_LIST_SPRITE(g_ListSprite[1]);
    GuideSetSpriteRect(g_ListSprite[1], 128, 44, 320, 154);
    GuideSetSpriteColor(g_ListSprite[1], 0, 0, 255, 8);
    GuideOpenWindow(&g_Window3, g_HeroWindowScript);
    GuideResetWindow(&g_Window3);
    switch (g_MateriaColor) {
    case MATERIA_MAGIC:
        g_WindowTextPtr = g_MagicMateria;
        break;
    case MATERIA_SUPPORT:
        g_WindowTextPtr = g_SupportMateria;
        break;
    case MATERIA_COMMAND:
        g_WindowTextPtr = g_CommandMateria;
        break;
    case MATERIA_INDEPENDENT:
        g_WindowTextPtr = g_IndependentMateria;
        break;
    case MATERIA_SUMMON:
        g_WindowTextPtr = g_SummonMateria;
        break;
    }
    GuidePlayProgram11();
}

#define SET_HIGHLIGHT(box, left, top)                                                                                  \
    box.active = 1;                                                                                                    \
    box.mode = 0;                                                                                                      \
    box.r = 0;                                                                                                         \
    box.g = 128;                                                                                                       \
    box.b = 0;                                                                                                         \
    box.x = left;                                                                                                      \
    box.y = top;                                                                                                       \
    box.w = 156;                                                                                                       \
    box.h = ROW_HEIGHT

void GuideUpdateMateriaColor(void) {
    s32 previous = g_MateriaColor;
    s32 idle = GuideUpdateMateriaColorInput();

    if (g_MonsterInput == 0x1000 && g_MateriaColor) {
        g_MateriaColor--;
    }
    if (g_MonsterInput == 0x4000 && g_MateriaColor < COLORS - 1) {
        g_MateriaColor++;
    }
    if (previous != g_MateriaColor) {
        GuidePlayProgram10();
    }
    SET_HIGHLIGHT(g_ListHighlight, -126, g_MateriaColor * ROW_HEIGHT - 76);
    if (GuideInputType(0) == 4) {
        GuideSetCursorPos(g_Cursor, 266, g_MateriaColor * ROW_HEIGHT + 37);
    }
    if (!idle || g_MonsterInput & 0x8A0) {
        g_MonsterPageState = STATE_CONFIRM;
        g_MonsterNextState = 2;
    } else if (g_Input1 & 0x40 || GuideHitTestBack()) {
        g_MonsterPageState = STATE_BACK;
        g_MonsterNextState = 0;
        g_Input1 |= 0x8A0;
        GuideCloseIfOpen();
    }
    GuideUpdateWindow(&g_Window2);
}

void GuideUpdateMateria(void) {
    u8 unused[16]; // The original keeps 16 more bytes on the stack.
    s32 previous = g_MateriaSelection[g_MateriaColor];
    s32 idle = GuideUpdateMateriaInput();

    if (g_MonsterInput == 0x1000 && g_MateriaSelection[g_MateriaColor] > 1) {
        g_MateriaSelection[g_MateriaColor] -= 2;
    }
    if (g_MonsterInput == 0x4000 && g_MateriaSelection[g_MateriaColor] < g_MateriaCount[g_MateriaColor] - 2) {
        g_MateriaSelection[g_MateriaColor] += 2;
        if (g_MateriaSelection[g_MateriaColor] >= g_MateriaCount[g_MateriaColor]) {
            g_MateriaSelection[g_MateriaColor] = g_MateriaCount[g_MateriaColor] - 1;
        }
    }
    if (g_MonsterInput == 0x8000 && g_MateriaSelection[g_MateriaColor] & 1) {
        g_MateriaSelection[g_MateriaColor]--;
    }
    if (g_MonsterInput == 0x2000 && !(g_MateriaSelection[g_MateriaColor] & 1) &&
        g_MateriaSelection[g_MateriaColor] < g_MateriaCount[g_MateriaColor] - 1) {
        g_MateriaSelection[g_MateriaColor]++;
    }
    if (previous != g_MateriaSelection[g_MateriaColor]) {
        GuidePlayProgram10();
        GuideCloseIfOpen();
    }
    if (g_FileOpen == 0) {
        GuideReadItemPicture(g_PreviewBuf);
    }
    SET_HIGHLIGHT(g_SubHighlight, g_MateriaSelection[g_MateriaColor] % 2 * COLUMN_WIDTH - 126,
                  g_MateriaSelection[g_MateriaColor] / 2 * ROW_HEIGHT - 76);
    if (GuideInputType(0) == 4) {
        GuideSetCursorPos(g_Cursor, g_MateriaSelection[g_MateriaColor] % 2 * COLUMN_WIDTH + 268,
                          g_MateriaSelection[g_MateriaColor] / 2 * ROW_HEIGHT + 38);
    }
    if (g_Input1 & 0x40 || GuideHitTestBack()) {
        g_MonsterPageState = STATE_BACK;
        g_MonsterNextState = 2;
        g_Input1 |= 0x8A0;
        GuideCloseIfOpen();
    } else if ((g_Input1 & 0x8A0 && !idle) || g_MonsterInput & 0x8A0) {
        g_MonsterPageState = STATE_CONFIRM;
        g_MonsterNextState = 3;
    }
    GuideUpdateWindow(&g_Window3);
}

void GuideOpenWeaponList(void) {
    GuideSpriteSpec spec;

    g_MonsterPageState = 2;
    g_ListHighlight.active = 0;
    GuideHideSprite(g_ListSprite[0]);
    CREATE_LIST_SPRITE(g_ListSprite[1]);
    GuideSetSpriteRect(g_ListSprite[1], 128, 44, 320, 112);
    GuideSetSpriteColor(g_ListSprite[1], 0, 0, 255, 8);
    GuideOpenWindow(&g_Window3, g_HeroWindowScript);
    GuideResetWindow(&g_Window3);
    switch (g_WeaponHero) {
    case CLOUD:
        g_WindowTextPtr = g_CloudWeapons;
        break;
    case TIFA:
        g_WindowTextPtr = g_TifaWeapons;
        break;
    case BARRET:
        g_WindowTextPtr = g_BarretWeapons;
        break;
    case RED_XIII:
        g_WindowTextPtr = g_RedWeapons;
        break;
    case AERITH:
        g_WindowTextPtr = g_AerithWeapons;
        break;
    case CID:
        g_WindowTextPtr = g_CidWeapons;
        break;
    case YUFFIE:
        g_WindowTextPtr = g_YuffieWeapons;
        break;
    case CAIT_SITH:
        g_WindowTextPtr = g_CaitWeapons;
        break;
    case VINCENT:
        g_WindowTextPtr = g_VincentWeapons;
        break;
    case SEPHIROTH:
        g_WindowTextPtr = g_SephirothWeapons;
        break;
    }
    GuidePlayProgram11();
}

void GuideUpdateWeaponHero(void) {
    u8 unused[16]; // The original keeps 16 more bytes on the stack.
    s32 previous = g_WeaponHero;
    s32 idle = GuideUpdateWeaponHeroInput();

    if (g_MonsterInput == 0x1000 && g_WeaponHero) {
        g_WeaponHero--;
    }
    if (g_MonsterInput == 0x4000 && g_WeaponHero < HEROES - 1) {
        g_WeaponHero++;
    }
    if (previous != g_WeaponHero) {
        GuidePlayProgram10();
    }
    SET_HIGHLIGHT(g_ListHighlight, -126, g_WeaponHero * ROW_HEIGHT - 76);
    if (GuideInputType(0) == 4) {
        GuideSetCursorPos(g_Cursor, 266, g_WeaponHero * ROW_HEIGHT + 37);
    }
    if (!idle || g_MonsterInput & 0x8A0) {
        g_MonsterPageState = STATE_CONFIRM;
        g_MonsterNextState = 2;
    } else if (g_Input1 & 0x40 || GuideHitTestBack()) {
        g_MonsterPageState = STATE_BACK;
        g_MonsterNextState = 0;
        g_Input1 |= 0x8A0;
    }
    GuideUpdateWindow(&g_Window2);
}

void GuideUpdateItems(void) {
    s32 previous, idle;
    s32 count, first, row, selection;
    u8 unused[16]; // The original keeps 16 more bytes on the stack.

    count = PAGE_ITEMS;
    previous = g_ItemSelection[g_ItemKind];
    idle = GuideUpdateItemInput();
    row = g_ItemSelection[g_ItemKind] % PAGE_ITEMS;
    first = g_ItemSelection[g_ItemKind] / PAGE_ITEMS * PAGE_ITEMS;
    if (first + PAGE_ITEMS >= g_ItemCount[g_ItemKind]) {
        count = g_ItemCount[g_ItemKind] - first;
    }
    if (g_MonsterInput == 0x1000 && row > 1) {
        g_ItemSelection[g_ItemKind] -= 2;
    }
    if (g_MonsterInput == 0x4000 && row < count - 2) {
        g_ItemSelection[g_ItemKind] += 2;
    }
    if (g_MonsterInput == 0x8000 && row & 1) {
        g_ItemSelection[g_ItemKind]--;
    }
    if (g_MonsterInput == 0x2000 && !(row & 1) && row < count - 1) {
        g_ItemSelection[g_ItemKind]++;
    }
    if (previous != g_ItemSelection[g_ItemKind]) {
        GuidePlayProgram10();
        GuideCloseIfOpen();
    }
    if (((g_Cursor[0].x > 140 && g_Cursor[0].y >= 10 && g_Cursor[0].x < 190 && g_Cursor[0].y < 22 &&
          g_Input1 & 0x8A0) ||
         g_MonsterInput == 4) &&
        g_ItemSelection[g_ItemKind] >= PAGE_ITEMS) {
        g_ItemSelection[g_ItemKind] -= PAGE_ITEMS;
        g_MonsterPageState = STATE_TURN_PAGE;
        g_MonsterNextState = 1;
        g_Input1 |= 0x8A0;
        if (GuideInputType(0) == 4) {
            g_ItemCursorX = g_Cursor[0].x;
            g_ItemCursorY = g_Cursor[0].y;
            GuideSetCursorPos(g_Cursor, 168, 15);
        }
        GuideCloseIfOpen();
        return;
    }
    if (((g_Cursor[0].x > 250 && g_Cursor[0].y >= 10 && g_Cursor[0].x < 300 && g_Cursor[0].y < 22 &&
          g_Input1 & 0x8A0) ||
         g_MonsterInput == 8) &&
        count == PAGE_ITEMS && first + PAGE_ITEMS != g_ItemCount[g_ItemKind]) {
        g_MonsterPageState = STATE_TURN_PAGE;
        g_MonsterNextState = 1;
        g_ItemSelection[g_ItemKind] += PAGE_ITEMS;
        g_Input1 |= 0x8A0;
        if (GuideInputType(0) == 4) {
            g_ItemCursorX = g_Cursor[0].x;
            g_ItemCursorY = g_Cursor[0].y;
            GuideSetCursorPos(g_Cursor, 282, 15);
        }
        GuideCloseIfOpen();
        return;
    }
    if (g_FileOpen == 0) {
        GuideReadItemPicture(g_PreviewBuf);
    }
    selection = g_ItemSelection[g_ItemKind] % PAGE_ITEMS;
    SET_HIGHLIGHT(g_ListHighlight, selection % 2 * COLUMN_WIDTH - 126, selection / 2 * ROW_HEIGHT - 76);
    if (GuideInputType(0) == 4) {
        GuideSetCursorPos(g_Cursor, selection % 2 * COLUMN_WIDTH + 268, selection / 2 * ROW_HEIGHT + 38);
    }
    if (!idle || g_MonsterInput & 0x8A0) {
        g_MonsterPageState = STATE_CONFIRM;
        g_MonsterNextState = 2;
    } else if (g_Input1 & 0x40 || GuideHitTestBack()) {
        g_MonsterPageState = STATE_BACK;
        g_MonsterNextState = 0;
        g_Input1 |= 0x8A0;
        GuideCloseIfOpen();
    }
    GuideUpdateWindow(&g_Window2);
    GuideUpdateWindow(&g_Window3);
}

void GuideUpdateWeapons(void) {
    u8 unused[16]; // The original keeps 16 more bytes on the stack.
    s32 previous = g_WeaponSelection[g_WeaponHero];
    s32 idle = GuideUpdateWeaponInput();

    if (g_MonsterInput == 0x1000 && g_WeaponSelection[g_WeaponHero] > 1) {
        g_WeaponSelection[g_WeaponHero] -= 2;
    }
    if (g_MonsterInput == 0x4000 && g_WeaponSelection[g_WeaponHero] < g_WeaponCount[g_WeaponHero] - 2) {
        g_WeaponSelection[g_WeaponHero] += 2;
        if (g_WeaponSelection[g_WeaponHero] >= g_WeaponCount[g_WeaponHero]) {
            g_WeaponSelection[g_WeaponHero] = g_WeaponCount[g_WeaponHero] - 1;
        }
    }
    if (g_MonsterInput == 0x8000 && g_WeaponSelection[g_WeaponHero] & 1) {
        g_WeaponSelection[g_WeaponHero]--;
    }
    if (g_MonsterInput == 0x2000 && !(g_WeaponSelection[g_WeaponHero] & 1) &&
        g_WeaponSelection[g_WeaponHero] < g_WeaponCount[g_WeaponHero] - 1) {
        g_WeaponSelection[g_WeaponHero]++;
    }
    if (previous != g_WeaponSelection[g_WeaponHero]) {
        GuidePlayProgram10();
        GuideCloseIfOpen();
    }
    if (g_FileOpen == 0) {
        GuideReadItemPicture(g_PreviewBuf);
    }
    SET_HIGHLIGHT(g_SubHighlight, g_WeaponSelection[g_WeaponHero] % 2 * COLUMN_WIDTH - 126,
                  g_WeaponSelection[g_WeaponHero] / 2 * ROW_HEIGHT - 76);
    if (GuideInputType(0) == 4) {
        GuideSetCursorPos(g_Cursor, g_WeaponSelection[g_WeaponHero] % 2 * COLUMN_WIDTH + 268,
                          g_WeaponSelection[g_WeaponHero] / 2 * ROW_HEIGHT + 38);
    }
    if (g_Input1 & 0x40 || GuideHitTestBack()) {
        g_MonsterPageState = STATE_BACK;
        g_MonsterNextState = 1;
        g_Input1 |= 0x8A0;
        GuideCloseIfOpen();
    } else if ((g_Input1 & 0x8A0 && !idle) || g_MonsterInput & 0x8A0) {
        g_MonsterPageState = STATE_CONFIRM;
        g_MonsterNextState = 3;
    }
    GuideUpdateWindow(&g_Window3);
}

s32 GuideUpdateMateriaColorInput(void) {
    s32 x = g_Cursor[0].x;
    s32 y;

    if (x >= 130 && (y = g_Cursor[0].y) >= 30 && x < 287 && y < 99) {
        if (x != g_MonsterCursorX || y != g_MonsterCursorY) {
            g_MateriaColor = (y - 30) / ROW_HEIGHT;
        }
        if (g_Input1 & 0x8A0) {
            return 0;
        }
    }
    return 1;
}

s32 GuideUpdateWeaponHeroInput(void) {
    s32 x = g_Cursor[0].x;
    s32 y;

    if (x >= 130 && (y = g_Cursor[0].y) >= 30 && x < 287 && y < 169) {
        if (x != g_MonsterCursorX || y != g_MonsterCursorY) {
            g_WeaponHero = (y - 30) / ROW_HEIGHT;
        }
        if (g_Input1 & 0x8A0) {
            return 0;
        }
    }
    return 1;
}

s32 GuideUpdateWeaponInput(void) {
    s32 x = g_Cursor[0].x;
    s32 y;

    if (x >= 130 && (y = g_Cursor[0].y) >= 30 && x < 451 && y < 141) {
        if (x != g_MonsterCursorX || y != g_MonsterCursorY) {
            s32 column = (x - 130) / COLUMN_WIDTH;
            s32 row = (y - 30) / ROW_HEIGHT;
            g_WeaponSelection[g_WeaponHero] = column + row * 2;
            if (g_WeaponSelection[g_WeaponHero] >= g_WeaponCount[g_WeaponHero]) {
                g_WeaponSelection[g_WeaponHero] = g_WeaponCount[g_WeaponHero] - 1;
            }
        }
        if (g_Input1 & 0x8A0) {
            return 0;
        }
    }
    return 1;
}

s32 GuideUpdateMateriaInput(void) {
    s32 x = g_Cursor[0].x;
    s32 y;

    if (x >= 130 && (y = g_Cursor[0].y) >= 30 && x < 451 && y < 183) {
        if (x != g_MonsterCursorX || y != g_MonsterCursorY) {
            s32 column = (x - 130) / COLUMN_WIDTH;
            s32 row = (y - 30) / ROW_HEIGHT;
            g_MateriaSelection[g_MateriaColor] = column + row * 2;
            if (g_MateriaSelection[g_MateriaColor] >= g_MateriaCount[g_MateriaColor]) {
                g_MateriaSelection[g_MateriaColor] = g_MateriaCount[g_MateriaColor] - 1;
            }
        }
        if (g_Input1 & 0x8A0) {
            return 0;
        }
    }
    return 1;
}

s32 GuideUpdateItemInput(void) {
    s32 x = g_Cursor[0].x;
    s32 y, selection;

    if (x >= 130 && (y = g_Cursor[0].y) >= 30 && x < 451 && y < 169) {
        if (x != g_MonsterCursorX || y != g_MonsterCursorY) {
            selection = (x - 130) / COLUMN_WIDTH + (y - 29) / ROW_HEIGHT * 2;
            g_ItemSelection[g_ItemKind] = g_ItemSelection[g_ItemKind] / PAGE_ITEMS * PAGE_ITEMS + selection;
            if (g_ItemSelection[g_ItemKind] >= g_ItemCount[g_ItemKind]) {
                g_ItemSelection[g_ItemKind] = g_ItemCount[g_ItemKind] - 1;
            }
        }
        if (g_Input1 & 0x8A0) {
            return 0;
        }
    }
    return 1;
}

void GuideTransferItemBank(void) {
    if (g_GuideAudioState != 3) {
        GuideTransferBank(&g_ItemBank);
    }
}

void GuidePrepareItemPage(GuidePage* page, s32 state) {
    if (state == -1) {
        if (GuidePreviousPage() == &g_RideMenuPage) {
            if (g_FileOpen == 1) {
                GuideFinishWholeFile(0);
            } else {
                g_RandomBgPath[10] = rand() % 9 + '1';
                GuideReadWholeFile(g_RandomBgPath, g_AlternateBody);
            }
            if (g_GuideAudioState != 3) {
                GuideOpenArchive("NPK_DF2.NPK");
                g_DeferBodyRead = 1;
                GuideBeginBank(&g_ItemBank);
                g_OnMonsterBankReady = GuideTransferItemBank;
            }
        }
    }
}

void GuideEnterItemPage(GuidePage* page, s32 state) {
    GuideSpriteSpec spec;
    RECT bounds = {0, 0, 512, 480};
    s32 offset;

    if (state == -1 && GuidePreviousPage() == &g_RideMenuPage) {
        if (g_GuideAudioState != 3) {
            GuideReadBank(&g_ItemBank);
        }
        setRECT(&bounds, 20, 10, 454, 190);
        GuideSetCursorBounds(g_Cursor, bounds);
        GuideOpenWindow(&g_Window0, &g_ItemTitleScript);
        GuideResetWindow(&g_Window0);
        GuideOpenWindow(&g_Window1, &g_ItemKindScript);
        GuideResetWindow(&g_Window1);
        CREATE_LIST_SPRITE(g_Sprites[0]);
        GuideSetSpriteRect(g_Sprites[0], 16, 20, 332, 16);
        GuideSetSpriteColor(g_Sprites[0], 0, 0, 255, 8);
        CREATE_LIST_SPRITE(g_Sprites[1]);
        GuideSetSpriteRect(g_Sprites[1], 16, 44, 104, 70);
        GuideSetSpriteColor(g_Sprites[1], 0, 0, 255, 8);
        CREATE_LIST_SPRITE(g_Sprites[4]);
        GuideSetSpriteRect(g_Sprites[4], 356, 20, 134, 16);
        GuideSetSpriteColor(g_Sprites[4], 0, 0, 255, 8);
        GuideUpdateWindow(&g_Window0);
        g_MonsterPageState = 0;
        // The original counts the offset of the highlight, not its number.
        for (offset = 2 * sizeof(g_Highlights[0]); offset >= 0; offset -= sizeof(g_Highlights[0])) {
            ((GuideHighlightBorder*)((u8*)g_Highlights + offset))->active = 0;
        }
    } else if (GuidePreviousPage() != &g_RideMenuPage) {
        GuideOpenWindow(&g_Window0, &g_ItemTitleScript);
        GuideResetWindow(&g_Window0);
        GuideOpenWindow(&g_Window1, &g_ItemKindScript);
        GuideResetWindow(&g_Window1);
        if (g_ItemKind != ITEM_WEAPON && g_ItemKind != ITEM_MATERIA) {
            GuideFormatItemPage(g_ItemKind, 0);
        } else {
            GuideOpenWindow(&g_Window3, g_HeroWindowScript);
            GuideResetWindow(&g_Window3);
        }
        GuideUpdateWindow(&g_Window0);
        GuideUpdateWindow(&g_Window1);
        GuideUpdateWindow(&g_Window2);
        GuideUpdateWindow(&g_Window3);
    } else {
        GuideCloseWindow(&g_Window0);
        GuideOpenWindow(&g_Window0, &g_ItemTitleScript);
        GuideResetWindow(&g_Window0);
        GuideCloseWindow(&g_Window1);
        GuideOpenWindow(&g_Window1, &g_ItemKindScript);
        GuideResetWindow(&g_Window1);
        GuideUpdateWindow(&g_Window0);
        if (g_GuideAudioState != 3) {
            GuideFinishBank(&g_ItemBank, 4, 32, 32);
            g_DeferBodyRead = 0;
            g_GuideAudioState = 3;
        }
        GuidePlaySequence(g_GuideSequence, 98, 98);
        GuideCloseIfOpen();
        g_OnMonsterBankReady = NULL;
    }
    if (GuidePreviousPage() == &g_RideMenuPage) {
        g_ItemKind = ITEM_WEAPON;
        g_WeaponHero = CLOUD;
        g_MateriaColor = MATERIA_MAGIC;
        memset(g_WeaponSelection, 0, sizeof(g_WeaponSelection));
        memset(g_ItemSelection, 0, sizeof(g_ItemSelection));
        memset(g_MateriaSelection, 0, sizeof(g_MateriaSelection));
    }
    g_Cursor[0].state = 1;
    g_Cursor[0].points = g_ItemKindPoints;
    g_Cursor[0].pointCount = ITEM_KINDS;
    g_PictureTurned = 0;
    g_MonsterWait = 0;
    g_MonsterDelay = 2;
}

void GuideUpdateItemPage(GuidePage* page) {
    if (g_MonsterDelay != 0) {
        g_MonsterDelay--;
    }
    g_MonsterCursorX = g_Cursor[0].x;
    g_MonsterCursorY = g_Cursor[0].y;
    g_MonsterInput = g_Input1;
    if (GuideInputType(0) == 1 && g_MonsterDelay == 0) {
        GuidePollCursor(g_Cursor, 1);
    }
    switch (g_MonsterPageState) {
    case 0:
        GuideUpdateItemKind();
        break;
    case 1:
        switch (g_ItemKind) {
        case ITEM_WEAPON:
            GuideUpdateWeaponHero();
            break;
        case ITEM_ARMOR:
        case ITEM_ACCESSORY:
        case ITEM_OTHER:
            GuideUpdateItems();
            break;
        case ITEM_MATERIA:
            GuideUpdateMateriaColor();
            break;
        }
        break;
    case 2:
        if (g_ItemKind != ITEM_WEAPON) {
            GuideUpdateMateria();
        } else {
            GuideUpdateWeapons();
        }
        break;
    case STATE_CONFIRM:
        if (g_MonsterWait == 8) {
            if (g_MonsterNextState == 1) {
                GuideOpenItemList();
            }
            if (g_MonsterNextState == 2) {
                switch (g_ItemKind) {
                case ITEM_WEAPON:
                    GuideOpenWeaponList();
                    break;
                case ITEM_ARMOR:
                case ITEM_ACCESSORY:
                case ITEM_OTHER:
                    g_MonsterPageState = 1;
                    GuideRequestPage(&g_ItemPicturePage);
                    GuidePlayProgram11();
                    break;
                case ITEM_MATERIA:
                    GuideOpenMateriaList();
                    break;
                }
            }
            if (g_MonsterNextState == 3) {
                g_MonsterPageState = 2;
                GuideRequestPage(&g_ItemPicturePage);
                GuidePlayProgram11();
            }
            g_MonsterWait = 0;
        } else {
            g_MonsterWait++;
        }
        break;
    case 126:
    case STATE_BACK:
        GuideSetCursorPos(g_Cursor, 52, 15);
        if (g_MonsterWait == 8) {
            if (g_MonsterNextState == 0) {
                g_MonsterPageState = 0;
                GuideCloseWindow(&g_Window2);
                GuideCloseWindow(&g_Window3);
                GuideFreeSprite(g_ListSprite[0]);
                g_ListHighlight.active = 0;
                g_Cursor[0].state = 1;
                g_Cursor[0].points = g_ItemKindPoints;
                g_Cursor[0].pointCount = ITEM_KINDS;
            }
            if (g_MonsterNextState == 1) {
                g_MonsterPageState = 1;
                GuideFreeSprite(g_ListSprite[1]);
                GuideShowSprite(g_ListSprite[0]);
                GuideCloseWindow(&g_Window3);
                GuideCloseWindow(&g_Window2);
                GuideOpenWindow(&g_Window2, g_HeroWindowScript);
                GuideResetWindow(&g_Window2);
                g_WindowTextPtr = g_HeroText;
                g_SubHighlight.active = 0;
            }
            if (g_MonsterNextState == 2) {
                g_MonsterPageState = 1;
                GuideFreeSprite(g_ListSprite[1]);
                GuideShowSprite(g_ListSprite[0]);
                GuideCloseWindow(&g_Window3);
                GuideCloseWindow(&g_Window2);
                GuideOpenWindow(&g_Window2, g_HeroWindowScript);
                GuideResetWindow(&g_Window2);
                g_WindowTextPtr = g_MateriaText;
                g_SubHighlight.active = 0;
            }
            g_MonsterWait = 0;
            GuidePlayProgram13();
        } else {
            g_MonsterWait++;
        }
        break;
    case STATE_TURN_PAGE:
        if (g_MonsterWait == 8) {
            g_MonsterPageState = 1;
            GuideFormatItemPage(g_ItemKind, 1);
            GuidePlayProgram11();
            g_MonsterWait = 0;
        } else {
            g_MonsterWait++;
        }
        break;
    }
    if (g_Input1 & 0x40 && g_MonsterPageState == 0) {
        GuideFreeAllSprites();
        GuideCloseWindow(&g_Window0);
        GuideCloseWindow(&g_Window1);
    } else {
        GuideSetMonsterHighlight(g_ItemKind);
        GuideDrawHelpShade();
    }
}

s32 GuideLeaveItemPage(GuidePage* page, s32 selection) {
    if (g_MonsterWait != 0 || g_MonsterPageState != 0) {
        return 0;
    }
    g_MonsterWait = 0;
    GuideCloseIfOpen();
    GuidePlayProgram13();
    return 1;
}

void GuideDrawItemPage(GuidePage* page) {
    s32 i;

    if (g_MenuHighlight.active != 0) {
        GuideDrawBorder(&g_MenuHighlight.border, &g_OrderingTables[g_Buffer], 5);
    }
    for (i = 0; i < 3; i++) {
        if (g_Highlights[i].active != 0) {
            GuideDrawBorder(&g_Highlights[i].border, &g_OrderingTables[g_Buffer], 4);
        }
    }
    GuideDrawWindow(&g_Window0);
    GuideDrawWindow(&g_Window1);
    GuideDrawWindow(&g_Window2);
    GuideDrawWindow(&g_Window3);
    GuideDrawWindow(&g_Window4);
    GuideDrawSprites();
}

// The arrows beside the page number
void GuideUpdatePrevItemsIcon(GuideListEntry* entry, GuideAnim* anim) {
    if (g_MonsterPageState == 1 && g_ItemKind != ITEM_WEAPON && g_ItemKind != ITEM_MATERIA &&
        g_ItemSelection[g_ItemKind] / PAGE_ITEMS != 0) {
        anim->wait = 0;
        anim->advance(anim, ANIM_LOOP);
    } else {
        anim->wait = 1;
    }
}

void GuideUpdateNextItemsIcon(GuideListEntry* entry, GuideAnim* anim) {
    if (g_MonsterPageState == 1 && g_ItemKind != ITEM_WEAPON && g_ItemKind != ITEM_MATERIA &&
        g_ItemSelection[g_ItemKind] / PAGE_ITEMS < (g_ItemCount[g_ItemKind] - 1) / PAGE_ITEMS) {
        anim->wait = 0;
        anim->advance(anim, ANIM_LOOP);
    } else {
        anim->wait = 1;
    }
}

// Pictures are packed in groups of five.
void GuideReadItemPicture(u8* dst) {
    char name[64];
    s32 offset, size, i, index;

    switch (g_ItemKind) {
    case ITEM_WEAPON:
        index = 0;
        for (i = 0; i < g_WeaponHero; i++) {
            index += g_WeaponCount[i];
        }
        index += g_WeaponSelection[g_WeaponHero];
        offset = g_WeaponPictures[index].offset;
        size = g_WeaponPictures[index].size;
        index /= 5;
        offset += g_WeaponGroups[index].offset;
        strcpy(name, "NPK_WEP.NPK");
        break;
    case ITEM_ARMOR:
        index = g_ItemSelection[g_ItemKind] / 5;
        offset = g_ArmorPictures[g_ItemSelection[g_ItemKind]].offset;
        size = g_ArmorPictures[g_ItemSelection[g_ItemKind]].size;
        offset += g_ArmorGroups[index].offset;
        strcpy(name, "NPK_BOU.NPK");
        break;
    case ITEM_ACCESSORY:
        index = g_ItemSelection[g_ItemKind] / 5;
        offset = g_AccessoryPictures[g_ItemSelection[g_ItemKind]].offset;
        size = g_AccessoryPictures[g_ItemSelection[g_ItemKind]].size;
        offset += g_AccessoryGroups[index].offset;
        strcpy(name, "NPK_ACC.NPK");
        break;
    case ITEM_MATERIA:
        index = 0;
        for (i = 0; i < g_MateriaColor; i++) {
            index += g_MateriaCount[i];
        }
        index += g_MateriaSelection[g_MateriaColor];
        offset = g_MateriaPictures[index].offset;
        size = g_MateriaPictures[index].size;
        strcpy(name, "ITEM\\MATER\\MATER.FFD");
        break;
    case ITEM_OTHER:
        index = g_ItemSelection[g_ItemKind] / 5;
        offset = g_OtherItemPictures[g_ItemSelection[g_ItemKind]].offset;
        size = g_OtherItemPictures[g_ItemSelection[g_ItemKind]].size;
        offset += g_OtherItemGroups[index].offset;
        strcpy(name, "NPK_ETC.NPK");
        break;
    }
    GuideOpenArchive(name);
    GuideSeekFile(offset);
    GuideReadArchive(dst, size);
    g_FileOpen = 1;
}

void GuideReadTownItemPicture(void) {
    char name[64];
    s32 offset, size;
    s32 group = g_MonsterIndex / 5;

    switch (g_MonsterClass) {
    case ITEM_WEAPON:
        offset = g_WeaponPictures[g_MonsterIndex].offset;
        size = g_WeaponPictures[g_MonsterIndex].size;
        offset += g_WeaponGroups[group].offset;
        strcpy(name, "NPK_WEP.NPK");
        break;
    case ITEM_ARMOR:
        offset = g_ArmorPictures[g_MonsterIndex].offset;
        size = g_ArmorPictures[g_MonsterIndex].size;
        offset += g_ArmorGroups[group].offset;
        strcpy(name, "NPK_BOU.NPK");
        break;
    case ITEM_ACCESSORY:
        offset = g_AccessoryPictures[g_MonsterIndex].offset;
        size = g_AccessoryPictures[g_MonsterIndex].size;
        offset += g_AccessoryGroups[group].offset;
        strcpy(name, "NPK_ACC.NPK");
        break;
    case ITEM_MATERIA:
        offset = g_MateriaPictures[g_MonsterIndex].offset;
        size = g_MateriaPictures[g_MonsterIndex].size;
        strcpy(name, "ITEM\\MATER\\MATER.FFD");
        break;
    case ITEM_OTHER:
        offset = g_OtherItemPictures[g_MonsterIndex].offset;
        size = g_OtherItemPictures[g_MonsterIndex].size;
        offset += g_OtherItemGroups[group].offset;
        strcpy(name, "NPK_ETC.NPK");
        break;
    }
    GuideOpenArchive(name);
    GuideSeekFile(offset);
    GuideReadArchive(g_AlternateBody, size);
}

void GuidePrepareItemPicture(GuidePage* page, s32 state) {
    if (state == -1) {
        g_ZoomRect.x = 32;
        g_ZoomRect.y = 22;
        g_ZoomRect.w = 448;
        g_ZoomRect.h = 200;
        switch (g_FileOpen) {
        case 0:
        default:
            if (g_PictureTurned == 0) {
                GuideReadItemPicture(g_PreviewBuf);
            } else {
                GuideReadItemPicture(g_BankBody);
            }
        case 1:
            GuideWaitRead(0);
            break;
        case 2:
            break;
        }
        GuideCloseFile();
        g_FileOpen = 3;
    }
    if (g_PictureTurned == 0) {
        GuideLoadTimSync((u_long*)g_PreviewBuf, 512, 0, 0, 480);
    } else {
        GuideLoadTimSync((u_long*)g_BankBody, 512, 0, 0, 480);
    }
}

void GuideEnterItemPicture(GuidePage* page, s32 state) {
    if (state != -1) {
        g_PictureTurned = 1;
        GuideCloseIfOpen();
    }
    g_PictureDelay = 10;
    g_MonsterWait = 0;
    g_PictureState = 0;
    g_PageFlags = 0;
    GuideSetTriggerMask(0);
}

void GuideUpdateItemPicture(GuidePage* page) {
    s32 previous;

    if (g_PictureDelay != 0) {
        g_PictureDelay--;
        return;
    }
    // Reads the next picture ahead.
    if (g_FileOpen == 0 && g_PictureState == 0) {
        switch (g_ItemKind) {
        case ITEM_WEAPON:
            if (g_WeaponSelection[g_WeaponHero] + 1 >= g_WeaponCount[g_WeaponHero]) {
                previous = 1;
            } else {
                previous = g_WeaponSelection[g_WeaponHero];
                g_WeaponSelection[g_WeaponHero]++;
                GuideReadItemPicture(g_BankBody);
                g_WeaponSelection[g_WeaponHero] = previous;
            }
            break;
        case ITEM_ARMOR:
        case ITEM_ACCESSORY:
        case ITEM_OTHER:
            if (g_ItemSelection[g_ItemKind] + 1 >= g_ItemCount[g_ItemKind]) {
                previous = 1;
            } else {
                previous = g_ItemSelection[g_ItemKind];
                g_ItemSelection[g_ItemKind]++;
                GuideReadItemPicture(g_BankBody);
                g_ItemSelection[g_ItemKind] = previous;
            }
            break;
        case ITEM_MATERIA:
            if (g_MateriaSelection[g_MateriaColor] + 1 >= g_MateriaCount[g_MateriaColor]) {
                previous = 1;
            } else {
                previous = g_MateriaSelection[g_MateriaColor];
                g_MateriaSelection[g_MateriaColor]++;
                GuideReadItemPicture(g_BankBody);
                g_MateriaSelection[g_MateriaColor] = previous;
            }
            break;
        }
    }
    switch (g_PictureState) {
    case 0:
        switch (g_ItemKind) {
        case ITEM_WEAPON:
            previous = g_WeaponSelection[g_WeaponHero];
            break;
        case ITEM_ARMOR:
        case ITEM_ACCESSORY:
        case ITEM_OTHER:
            previous = g_ItemSelection[g_ItemKind];
            break;
        case ITEM_MATERIA:
            previous = g_MateriaSelection[g_MateriaColor];
            break;
        }
        g_MonsterInput = g_Input1;
        if (GuideInputType(0) == 1) {
            g_PageFlags = 1;
            GuidePollCursor(g_Cursor, 1);
            if (g_Cursor[0].x > 0 && g_Cursor[0].x < 50 && g_Input1 & 0x8A0) {
                g_MonsterInput = 4;
            }
            if (g_Cursor[0].x >= 464 && g_Input1 & 0x8A0) {
                g_MonsterInput = 8;
            }
        } else {
            g_PageFlags = 0;
        }
        switch (g_ItemKind) {
        case ITEM_WEAPON:
            if (g_MonsterInput & 0x8004 && g_WeaponSelection[g_WeaponHero] != 0) {
                g_WeaponSelection[g_WeaponHero]--;
                g_PictureDirection = 0;
                GuideCloseIfOpen();
            } else if (g_MonsterInput & 0x2008 && g_WeaponSelection[g_WeaponHero] < g_WeaponCount[g_WeaponHero] - 1) {
                g_WeaponSelection[g_WeaponHero]++;
                g_PictureDirection = 1;
            }
            if (previous != g_WeaponSelection[g_WeaponHero]) {
                g_Input1 |= 0x8A0;
                g_PictureState = STATE_CONFIRM;
            }
            break;
        case ITEM_ARMOR:
        case ITEM_ACCESSORY:
        case ITEM_OTHER:
            if (g_MonsterInput & 0x8004 && g_ItemSelection[g_ItemKind] != 0) {
                g_ItemSelection[g_ItemKind]--;
                g_PictureDirection = 0;
                GuideCloseIfOpen();
            } else if (g_MonsterInput & 0x2008 && g_ItemSelection[g_ItemKind] < g_ItemCount[g_ItemKind] - 1) {
                g_ItemSelection[g_ItemKind]++;
                g_PictureDirection = 1;
            }
            if (previous != g_ItemSelection[g_ItemKind]) {
                g_Input1 |= 0x8A0;
                g_PictureState = STATE_CONFIRM;
            }
            break;
        case ITEM_MATERIA:
            if (g_MonsterInput & 0x8004 && g_MateriaSelection[g_MateriaColor] != 0) {
                g_MateriaSelection[g_MateriaColor]--;
                g_PictureDirection = 0;
                GuideCloseIfOpen();
            } else if (g_MonsterInput & 0x2008 &&
                       g_MateriaSelection[g_MateriaColor] < g_MateriaCount[g_MateriaColor] - 1) {
                g_MateriaSelection[g_MateriaColor]++;
                g_PictureDirection = 1;
            }
            if (previous != g_MateriaSelection[g_MateriaColor]) {
                g_Input1 |= 0x8A0;
                g_PictureState = STATE_CONFIRM;
            }
            break;
        }
        if (g_Input1 & 0x40) {
            g_PictureTurned = 0;
            GuidePlayProgram13();
            GuideCloseIfOpen();
            GuideSetTriggerMask(0x40);
        }
        break;
    case STATE_CONFIRM:
        g_PageFlags = 0;
        if (g_MonsterWait == 8) {
            if (g_PictureDirection >= 0 && g_PictureDirection < 2) {
                g_PictureState = 0;
                GuideRequestPage(&g_ItemPicturePage);
                g_GrowWipe.before = GuidePlayDataProgram18;
                GuideSetPageLink(&g_ItemPictureLinks[g_PictureDirection]);
            }
            g_MonsterWait = 0;
        } else {
            g_MonsterWait++;
        }
        break;
    }
}

// The arrows beside a picture
void GuideUpdatePrevItemIcon(GuideListEntry* entry, GuideAnim* anim) {
    s32 selection;

    anim->wait = 1;
    if (g_PictureState != STATE_CONFIRM && g_PictureDelay == 0) {
        if (g_ItemKind != ITEM_WEAPON && g_ItemKind != ITEM_MATERIA) {
            selection = g_ItemSelection[g_ItemKind];
        } else if (g_ItemKind == ITEM_MATERIA) {
            selection = g_MateriaSelection[g_MateriaColor];
        } else {
            selection = g_WeaponSelection[g_WeaponHero];
        }
        if (selection != 0) {
            anim->wait = 0;
            anim->advance(anim, ANIM_LOOP);
        }
    }
}

void GuideUpdateNextItemIcon(GuideListEntry* entry, GuideAnim* anim) {
    s32 selection, last;

    anim->wait = 1;
    if (g_PictureState != STATE_CONFIRM && g_PictureDelay == 0) {
        if (g_ItemKind != ITEM_WEAPON && g_ItemKind != ITEM_MATERIA) {
            last = g_ItemCount[g_ItemKind] - 1;
            selection = g_ItemSelection[g_ItemKind];
        } else if (g_ItemKind == ITEM_MATERIA) {
            last = g_MateriaCount[g_MateriaColor] - 1;
            selection = g_MateriaSelection[g_MateriaColor];
        } else {
            last = g_WeaponCount[g_WeaponHero] - 1;
            selection = g_WeaponSelection[g_WeaponHero];
        }
        if (selection < last) {
            anim->wait = 0;
            anim->advance(anim, ANIM_LOOP);
        }
    }
}

void GuideMonsterFile(char* name, s32* offset, s32* size) {
    s32 group = g_MonsterIndex / 5;

    switch (g_MonsterClass) {
    case ITEM_WEAPON:
        *offset = g_WeaponPictures[g_MonsterIndex].offset;
        *size = g_WeaponPictures[g_MonsterIndex].size;
        *offset += g_WeaponGroups[group].offset;
        strcpy(name, "NPK_WEP.NPK");
        break;
    case ITEM_ARMOR:
        *offset = g_ArmorPictures[g_MonsterIndex].offset;
        *size = g_ArmorPictures[g_MonsterIndex].size;
        *offset += g_ArmorGroups[group].offset;
        strcpy(name, "NPK_BOU.NPK");
        break;
    case ITEM_ACCESSORY:
        *offset = g_AccessoryPictures[g_MonsterIndex].offset;
        *size = g_AccessoryPictures[g_MonsterIndex].size;
        *offset += g_AccessoryGroups[group].offset;
        strcpy(name, "NPK_ACC.NPK");
        break;
    case ITEM_MATERIA:
        *offset = g_MateriaPictures[g_MonsterIndex].offset;
        *size = g_MateriaPictures[g_MonsterIndex].size;
        strcpy(name, "ITEM\\MATER\\MATER.FFD");
        break;
    case ITEM_OTHER:
        *offset = g_OtherItemPictures[g_MonsterIndex].offset;
        *size = g_OtherItemPictures[g_MonsterIndex].size;
        *offset += g_OtherItemGroups[group].offset;
        strcpy(name, "NPK_ETC.NPK");
        break;
    }
}

void GuidePrepareTownItem(GuidePage* page, s32 state) {
    char name[64];
    s32 offset, size;

    if (state == -1) {
        switch (g_FileOpen) {
        case 1:
            GuideWaitRead(0);
            break;
        case 2:
            break;
        case 0:
        default:
            GuideMonsterFile(name, &offset, &size);
            GuideOpenArchive(name);
            GuideSeekFile(offset);
            GuideReadArchiveSync(g_AlternateBody, size);
            break;
        }
        GuideCloseFile();
        g_FileOpen = 3;
    }
    GuideLoadTimSync((u_long*)g_AlternateBody, 512, 0, 0, 480);
}

void GuideEnterTownItem(GuidePage* page, s32 state) {
    g_PageFlags = 0;
    g_PictureDelay = 4;
    GuideSetTriggerMask(0);
    if (state != -1) {
        GuideCloseIfOpen();
    }
}

void GuideUpdateTownItem(GuidePage* page) {
    GuideMap town;

    if (g_FileOpen == 0) {
        GuideCloseIfOpen();
        town = g_TownTable[g_SelectedTown];
        GuideOpenArchive("TOWN\\FF_TTOWN.NPK");
        GuideSeekFile(town.offset + town.subOffset);
        GuideBeginPackedRead(g_AlternateBody);
        g_FileOpen = 1;
    }
    if (g_PictureDelay != 0) {
        g_PictureDelay--;
        return;
    }
    GuidePollCursor(g_Cursor, 1);
    if (g_Input1 & 0x40) {
        GuideRequestPage(&g_TownPage);
        GuideSetPageLink(&g_TownLink);
    }
}

void GuideLeaveTownItem(GuidePage* page) { GuideSetTriggerMask(0x40); }

// Lists of a town: what a shop sells or where a lift goes. From twelve lines on they have two columns.
#define TWO_COLUMNS 12
#define CHOICE_WIDTH 160 // one pixel less than the columns of the item pages

void GuideUpdateTownSelect(void) {
    s32 previous = g_TownChoiceCursor;
    s32 idle, i, index;

    g_MonsterInput = g_Input1;
    idle = GuideUpdateTownChoiceInput();
    if (g_TownChoiceCount >= TWO_COLUMNS) {
        if (g_Input1 == 0x1000 && g_TownChoiceCursor >= 2) {
            if (g_TownChoices[g_TownChoiceCursor - 2].kind == CHOICE_HEADING) {
                if (g_TownChoiceCursor - 2 >= 4) {
                    g_TownChoiceCursor -= 4;
                }
            } else {
                g_TownChoiceCursor -= 2;
            }
        }
        if (g_Input1 == 0x4000 && g_TownChoiceCursor < g_TownChoiceCount - 2 &&
            g_TownChoices[g_TownChoiceCursor + 2].kind != CHOICE_HEADING) {
            g_TownChoiceCursor += 2;
        }
        if (g_Input1 == 0x8000 && g_TownChoiceCursor & 1 &&
            g_TownChoices[g_TownChoiceCursor - 1].kind != CHOICE_HEADING) {
            g_TownChoiceCursor--;
        }
        if (g_Input1 == 0x2000 && !(g_TownChoiceCursor & 1) && g_TownChoiceCursor < g_TownChoiceCount - 1 &&
            g_TownChoices[g_TownChoiceCursor + 1].kind != CHOICE_HEADING) {
            g_TownChoiceCursor++;
        }
    } else {
        if (g_Input1 == 0x1000 && g_TownChoiceCursor != 0 &&
            g_TownChoices[g_TownChoiceCursor - 1].kind != CHOICE_HEADING) {
            g_TownChoiceCursor--;
        }
        if (g_Input1 == 0x4000 && g_TownChoiceCursor < g_TownChoiceCount - 1) {
            g_TownChoiceCursor++;
        }
    }
    if (previous != g_TownChoiceCursor) {
        GuidePlayProgram10();
        GuideCloseIfOpen();
    }
    if (g_FileOpen == 0) {
        if (g_TownChoices[g_TownChoiceCursor].kind == CHOICE_FLOOR) {
            g_SelectedTown = g_TownChoices[g_TownChoiceCursor].list;
        } else {
            switch (g_TownChoices[g_TownChoiceCursor].kind) {
            case ITEM_WEAPON:
                index = 0;
                for (i = 0; i < g_TownChoices[g_TownChoiceCursor].list; i++) {
                    index += g_WeaponCount[i];
                }
                g_MonsterIndex = index + g_TownChoices[g_TownChoiceCursor].index;
                break;
            case ITEM_ARMOR:
            case ITEM_ACCESSORY:
            case ITEM_OTHER:
                g_MonsterIndex = g_TownChoices[g_TownChoiceCursor].index;
                break;
            case ITEM_MATERIA:
                index = 0;
                for (i = 0; i < g_TownChoices[g_TownChoiceCursor].list; i++) {
                    index += g_MateriaCount[i];
                }
                g_MonsterIndex = index + g_TownChoices[g_TownChoiceCursor].index;
                break;
            }
            g_MonsterClass = g_TownChoices[g_TownChoiceCursor].kind;
            GuideReadTownItemPicture();
            g_FileOpen = 1;
        }
    }
    g_MenuHighlight.active = 1;
    g_MenuHighlight.border.attribute = 0;
    g_MenuHighlight.border.r = 0;
    g_MenuHighlight.border.g = 128;
    g_MenuHighlight.border.b = 0;
    if (g_TownChoiceCount >= TWO_COLUMNS) {
        g_MenuHighlight.border.x = g_TownChoiceCursor % 2 * CHOICE_WIDTH - 126;
        g_MenuHighlight.border.y = g_TownChoiceCursor / 2 * ROW_HEIGHT - 76;
    } else {
        g_MenuHighlight.border.x = -126;
        g_MenuHighlight.border.y = g_TownChoiceCursor * ROW_HEIGHT - 76;
    }
    g_MenuHighlight.border.width = 156;
    g_MenuHighlight.border.height = ROW_HEIGHT;
    if (GuideInputType(0) == 4) {
        if (g_TownChoiceCount >= TWO_COLUMNS) {
            GuideSetCursorPos(g_Cursor, g_TownChoiceCursor % 2 * CHOICE_WIDTH + 268,
                              g_TownChoiceCursor / 2 * ROW_HEIGHT + 38);
        } else {
            GuideSetCursorPos(g_Cursor, 268, g_TownChoiceCursor * ROW_HEIGHT + 38);
        }
    }
    if (g_Input1 & 0x40) {
        GuideFreeSprite(g_Sprites[0]);
        GuideCloseWindow(&g_Window0);
        GuidePlayProgram13();
        GuideCloseIfOpen();
    } else if (g_MonsterInput & 0x8A0 || !idle) {
        if (g_TownChoices[g_TownChoiceCursor].kind == CHOICE_FLOOR) {
            g_MonsterPageState = 199;
            g_MonsterNextState = 101;
        } else {
            g_MonsterPageState = STATE_CONFIRM;
            g_MonsterNextState = 1;
        }
    }
}

// Takes the names out of the texts of the item pages, whose lines hold two names each.
void GuideFormatTownChoices(void) {
    char name[64];
    s32 i, offset, length;

    memset(g_MonsterTextBuf, 0, sizeof(g_MonsterTextBuf));
    g_WindowTextPtr = g_MonsterTextBuf;
    for (i = 0; i < g_TownChoiceCount; i++) {
        memset(name, 0, sizeof(name));
        switch (g_TownChoices[i].kind) {
        case ITEM_WEAPON:
            offset = g_TownChoices[i].index * 18 + g_TownChoices[i].index / 2;
            if (g_TownChoices[i].index % 2) {
                offset += 2;
            }
            switch (g_TownChoices[i].list) {
            case CLOUD:
                strncpy(name, g_CloudWeapons + offset, 16);
                strcat(g_MonsterTextBuf, name);
                break;
            case TIFA:
                strncpy(name, g_TifaWeapons + offset, 16);
                strcat(g_MonsterTextBuf, name);
                break;
            case BARRET:
                strncpy(name, g_BarretWeapons + offset, 16);
                strcat(g_MonsterTextBuf, name);
                break;
            case RED_XIII:
                strncpy(name, g_RedWeapons + offset, 16);
                strcat(g_MonsterTextBuf, name);
                break;
            case AERITH:
                strncpy(name, g_AerithWeapons + offset, 16);
                strcat(g_MonsterTextBuf, name);
                break;
            case CID:
                strncpy(name, g_CidWeapons + offset, 16);
                strcat(g_MonsterTextBuf, name);
                break;
            case YUFFIE:
                strncpy(name, g_YuffieWeapons + offset, 16);
                strcat(g_MonsterTextBuf, name);
                break;
            case CAIT_SITH:
                if (g_TownChoices[i].index & 1) {
                    strncpy(name, g_CaitWeapons + offset, 16);
                } else {
                    strncpy(name, g_CaitWeapons + offset, 18);
                }
                strcat(g_MonsterTextBuf, name);
                break;
            case VINCENT:
                strncpy(name, g_VincentWeapons + offset, 16);
                strcat(g_MonsterTextBuf, name);
                break;
            }
            break;
        case ITEM_ARMOR:
            strcpy(name, g_ArmorNames[g_TownChoices[i].index]);
            strcat(g_MonsterTextBuf, g_ArmorNames[g_TownChoices[i].index]);
            break;
        case ITEM_ACCESSORY:
            strcpy(name, g_AccessoryNames[g_TownChoices[i].index]);
            strcat(g_MonsterTextBuf, g_AccessoryNames[g_TownChoices[i].index]);
            break;
        case ITEM_MATERIA:
            offset = g_TownChoices[i].index * 20 + g_TownChoices[i].index / 2;
            switch (g_TownChoices[i].list) {
            case MATERIA_MAGIC:
                strncpy(name, g_MagicMateria + offset, 20);
                strcat(g_MonsterTextBuf, name);
                break;
            case MATERIA_SUPPORT:
                strncpy(name, g_SupportMateria + offset, 20);
                strcat(g_MonsterTextBuf, name);
                break;
            case MATERIA_COMMAND:
                strncpy(name, g_CommandMateria + offset, 20);
                strcat(g_MonsterTextBuf, name);
                break;
            case MATERIA_INDEPENDENT:
                strncpy(name, g_IndependentMateria + offset, 20);
                strcat(g_MonsterTextBuf, name);
                break;
            case MATERIA_SUMMON:
                strncpy(name, g_SummonMateria + offset, 20);
                strcat(g_MonsterTextBuf, name);
                break;
            }
            break;
        case ITEM_OTHER:
            strcpy(name, g_OtherItemNames[g_TownChoices[i].index]);
            strcat(g_MonsterTextBuf, g_OtherItemNames[g_TownChoices[i].index]);
            break;
        case CHOICE_HEADING:
            strcpy(name, g_ShopHeadings[g_TownChoices[i].index]);
            strcat(g_MonsterTextBuf, name);
            break;
        case CHOICE_FLOOR:
            strcpy(name, g_FloorNames[g_TownChoices[i].index]);
            strcat(g_MonsterTextBuf, name);
            break;
        }
        if (g_TownChoiceCount >= TWO_COLUMNS) {
            length = strlen(name);
            if (i % 2 == 0) {
                while (length < 20) {
                    strcat(g_MonsterTextBuf, "　");
                    length += 2;
                }
            } else {
                strcat(g_MonsterTextBuf, "　\n");
            }
        } else if (i < g_TownChoiceCount - 1) {
            strcat(g_MonsterTextBuf, "　\n");
        }
    }
    GuideOpenWindow(&g_Window0, g_HeroWindowScript);
    GuideResetWindow(&g_Window0);
}

s32 GuideUpdateTownChoiceInput(void) {
    s32 rows = g_TownChoiceCount;
    s32 wider = 0;
    s32 previous = g_TownChoiceCursor;
    s32 column, row;

    if (g_TownChoiceCount >= TWO_COLUMNS) {
        rows = g_TownChoiceCount - g_TownChoiceCount / 2;
        wider = 157;
    }
    if (g_Cursor[0].x >= 126 && g_Cursor[0].y >= 31 && g_Cursor[0].x < wider + 293 &&
        g_Cursor[0].y < rows * ROW_HEIGHT + 30) {
        if (g_Cursor[0].x != g_MonsterCursorX || g_Cursor[0].y != g_MonsterCursorY) {
            if (g_TownChoiceCount >= TWO_COLUMNS) {
                column = (g_Cursor[0].x - 126) / 162;
                row = (g_Cursor[0].y - 30) / ROW_HEIGHT;
                g_TownChoiceCursor = row * 2 + column;
            } else {
                g_TownChoiceCursor = (g_Cursor[0].y - 30) / ROW_HEIGHT;
            }
            if (g_TownChoices[g_TownChoiceCursor].kind == CHOICE_HEADING) {
                g_TownChoiceCursor = previous;
            }
        }
        if (g_Input1 & 0x8A0) {
            return 0;
        }
    }
    return 1;
}

s32 g_MonsterViewerFlag = 0;

void GuidePrepareShop(GuidePage* page, s32 state) {
    if (state == -1) {
        g_MonsterViewerFlag = 0;
    }
}

void GuideEnterShop(GuidePage* page, s32 state) {
    GuideSpriteSpec spec;
    s32 rows = g_TownChoiceCount - g_TownChoiceCount / 2;

    if (state == -1) {
        GuideFormatTownChoices();
        GuideInitCursor(g_Cursor, 0, 256, 120, 32, 32, 3, 3);
        CREATE_LIST_SPRITE(g_Sprites[0]);
        if (g_TownChoiceCount >= TWO_COLUMNS) {
            GuideSetSpriteRect(g_Sprites[0], 128, 44, 320, rows * ROW_HEIGHT);
        } else {
            GuideSetSpriteRect(g_Sprites[0], 128, 44, 160, g_TownChoiceCount * ROW_HEIGHT);
        }
        GuideSetSpriteColor(g_Sprites[0], 0, 0, 255, 8);
        g_MonsterPageState = 1;
        g_TownChoiceCursor = 0;
        if (g_TownChoices[0].kind == CHOICE_HEADING) {
            g_TownChoiceCursor = 1;
        }
        if (g_TownChoices[1].kind == CHOICE_HEADING) {
            g_TownChoiceCursor++;
        }
        g_PageFlags = 1;
        GuideSetTriggerMask(0);
    }
    g_MonsterWait = 0;
    g_MonsterDelay = 2;
}

void GuideUpdateShop(GuidePage* page) {
    GuideMap town;

    if (g_MonsterDelay != 0) {
        g_MonsterDelay--;
    }
    g_MonsterCursorX = g_Cursor[0].x;
    g_MonsterCursorY = g_Cursor[0].y;
    g_MonsterInput = g_Input1;
    if (GuideInputType(0) == 1 && g_MonsterDelay == 0) {
        GuidePollCursor(g_Cursor, 1);
    }
    g_PageFlags = 1;
    switch (g_MonsterPageState) {
    case 0:
        GuideUpdateTownSelect();
        GuideUpdateWindow(&g_Window0);
        break;
    case 1:
        if (GuideInputType(0) == 1) {
            g_PageFlags = 1;
        } else {
            g_PageFlags = 0;
        }
        g_MonsterViewerFlag = 0;
        break;
    case STATE_CONFIRM:
        if (g_MonsterWait == 8) {
            g_MenuHighlight.active = 0;
            g_MonsterPageState = g_MonsterNextState;
            GuideWaitRead(0);
            GuideCloseIfOpen();
            GuideLoadTimSync((u_long*)g_AlternateBody, 512, 0, 0, 480);
            GuidePlayProgram11();
            g_MonsterWait = 0;
        } else {
            g_MonsterWait++;
        }
        break;
    }
    if (g_Input1 & 0x40) {
        if (g_MonsterPageState == 0) {
            town = g_TownTable[g_SelectedTown];
            GuideOpenArchive("TOWN\\FF_TTOWN.NPK");
            GuideSeekFile(town.offset + town.subOffset);
            GuideBeginPackedRead(g_AlternateBody);
            g_FileOpen = 1;
            GuideRequestPage(&g_TownPage);
            GuideSetPageLink(&g_TownLink);
        } else if (g_MonsterPageState != STATE_CONFIRM) {
            g_MonsterPageState--;
            GuidePlayProgram13();
        }
    }
}

s32 GuideCancelShop(GuidePage* page, s32 selection) {
    if (g_MonsterPageState == 0) {
        return 1;
    }
    g_MonsterPageState--;
    return 0;
}

void GuideDrawShop(GuidePage* page) {
    if (g_MenuHighlight.active != 0) {
        GuideDrawBorder(&g_MenuHighlight.border, &g_OrderingTables[g_Buffer], 4);
    }
    if (g_MonsterPageState != 1) {
        GuideDrawWindow(&g_Window0);
        GuideDrawSprites();
    }
}

void GuideLeaveShop(GuidePage* page) { GuideSetTriggerMask(0x40); }

void GuideUpdateTownArrow(GuideListEntry* entry, GuideAnim* anim) {
    if (g_MonsterViewerFlag != 0 && g_TownTable[g_SelectedTown].marks & 2) {
        anim->brightness = 128;
        anim->advance(anim, ANIM_LOOP);
    } else {
        anim->wait = 1;
        anim->brightness = 0;
    }
}

void GuideUpdateTownMark(GuideListEntry* entry, GuideAnim* anim) {
    if (g_MonsterViewerFlag != 0) {
        anim->brightness = 128;
        anim->advance(anim, ANIM_LOOP);
    } else {
        anim->wait = 1;
        anim->brightness = 0;
    }
}

void GuidePrepareFloors(GuidePage* page, s32 state) {
    if (state == -1) {
        g_MonsterViewerFlag = 1;
        g_TownIndex = g_SelectedTown;
    }
}

void GuideEnterFloors(GuidePage* page, s32 state) {
    GuideSpriteSpec spec;
    s32 rows = g_TownChoiceCount - g_TownChoiceCount / 2;

    if (state == -1) {
        GuideFormatTownChoices();
        GuideInitCursor(g_Cursor, 0, 256, 120, 32, 32, 3, 3);
        CREATE_LIST_SPRITE(g_Sprites[0]);
        if (g_TownChoiceCount >= TWO_COLUMNS) {
            GuideSetSpriteRect(g_Sprites[0], 128, 44, 320, rows * ROW_HEIGHT);
        } else {
            GuideSetSpriteRect(g_Sprites[0], 128, 44, 160, g_TownChoiceCount * ROW_HEIGHT);
        }
        GuideSetSpriteColor(g_Sprites[0], 0, 0, 255, 8);
        g_MonsterPageState = 0;
        g_TownChoiceCursor = 0;
        if (g_TownChoices[0].kind == CHOICE_HEADING) {
            g_TownChoiceCursor = 1;
        }
        if (g_TownChoices[1].kind == CHOICE_HEADING) {
            g_TownChoiceCursor++;
        }
        g_PageFlags = 0;
        GuideSetTriggerMask(0);
    }
    g_MonsterWait = 0;
    g_MonsterDelay = 2;
}
