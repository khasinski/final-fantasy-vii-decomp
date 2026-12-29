//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "monster.h"
#include "audio.h"

// The lists of the item pages. Weapons are divided by hero and materia by colour, the other kinds have pages of twenty
// names. All lists have two columns.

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
s32 g_ItemCursorX;
s32 g_ItemCursorY;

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
