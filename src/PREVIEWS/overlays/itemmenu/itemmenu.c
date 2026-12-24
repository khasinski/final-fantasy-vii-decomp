//! PSYQ=3.3 CC1=2.7.2

#include "menu/menu.h"

// Item-menu screen/sub-state selector.
typedef enum {
    ITEMMENU_SCREEN_SELECTOR = 0,
    ITEMMENU_SCREEN_USE = 1,
    ITEMMENU_SCREEN_ITEM_SELECTED = 2,
    ITEMMENU_SCREEN_KEY_ITEMS = 3,
    ITEMMENU_SCREEN_ARRANGE_SELECT = 4,
    ITEMMENU_SCREEN_ARRANGE_CUSTOM = 5
} ItemMenuScreen;

typedef enum {
    USE_ITEM_MENU_SELECTED = 0,
    ARRANGE_MENU_SELECTED = 1,
    KEY_ITEMS_MENU_SELECTED = 2,
} ItemMenuSelected;

typedef enum {
    ITEM_ARRANGE_CUSTOMIZE = 0,
    ITEM_ARRANGE_FIELD = 1,
    ITEM_ARRANGE_BATTLE = 2,
    ITEM_ARRANGE_THROW = 3,
    ITEM_ARRANGE_TYPE = 4,
    ITEM_ARRANGE_NAME = 5,
    ITEM_ARRANGE_MOST = 6,
    ITEM_ARRANGE_LEAST = 7,
} ItemArrangeMode;

#define SORT_KEY_EMPTY_SLOT 20000

#define LIMIT_FINAL 0x200 // the limit learned from a manual
#define KEY_ITEM_NONE 0xFF
#define SAVE_CRYSTAL_USED_FLAG 0x1
#define SAVE_CRYSTAL_USABLE_FLAG 0x2

#define MAX_KEY_ITEMS 64
#define MAX_STOLEN_MATERIA 48
#define NOTIFICATION_TEXT_SIZE 80
#define NUM_LIMIT_SLOTS 10
#define NUM_ITEM_TABS 3

// What the menu says when a limit manual is used.
typedef enum {
    LIMIT_MANUAL_LEARNED,
    LIMIT_MANUAL_TOO_EARLY,
    LIMIT_MANUAL_WRONG_CHARACTER,
    NUM_LIMIT_MANUAL_TEXTS,
} LimitManualText;

#define NUM_BACKUP_MATERIA 3

// What ITEMMENU_BackupCharacterMateria keeps in Savemap.yuffie_stolen_materia.
typedef struct {
    u8 partyID[NUM_PARTY];
    u8 pad;
    u8 weapon;
    u8 armor;
    s32 weaponMateria[NUM_MATERIA_ROW];
    s32 armorMateria[NUM_MATERIA_ROW];
    s32 materia[NUM_BACKUP_MATERIA];
} CharacterBackup;


#ifdef ITEM_ONE_COLUMN
#define ITEM_COLUMNS 1
#define ITEM_PANEL_FRAMES 0
#define ITEM_CELL(table) CURSOR_ROW(table)
#define ITEM_CURSOR_X(table) 169
#define ARRANGE_WIDTH 87
#else
#define ITEM_COLUMNS 2
#define ITEM_CELL(table) CURSOR_CELL(table)
#define ITEM_CURSOR_X(table) ((table).column * 166 + 3)
#define ITEM_PANEL_FRAMES 10
#define ARRANGE_WIDTH 55
#define TAB_LABEL_SIZE 8
#define TAB_WIDTH 56
#define LIMIT_MANUAL_TEXT_SIZE 40
#endif
#define ITEM_ROWS (MAX_INVENTORY_COUNT / ITEM_COLUMNS)

typedef s32 (*SortCmp)(s32 a, s32 b, u16** items);
typedef void (*SortSwap)(s32 a, s32 b, u16** items);

#ifdef ITEM_ONE_COLUMN
#include "../../../retail/itemmenu/messages.inc"
#else
// LimitManualText of each manual, then Cait Sith's answer
u8 g_LimitManualText[25][LIMIT_MANUAL_TEXT_SIZE] = {
    _S("そうか！　わかったぞ。"),
    _S("良くわからないな……"),
    _S("興味ないな。"),
    _S("おぅ、簡単じゃねぇか！"),
    _S("うぉぉぉぉ、頭痛いぜ！？"),
    _S("なんだこりゃ？　関係ねぇぜ！"),
    _S("ふ～ん、そうか、そうなんだ。"),
    _S("なんだか良くわからない……"),
    _S("あれ、これは違う人のね。"),
    _S("これでいい、かな。"),
    _S("いま、まだダメみたい。"),
    _S("これ、わたしのじゃないよ～。"),
    _S("オイラ、おぼえたよ～！"),
    _S("わかんないよ～！"),
    _S("オイラ、関係なさそうだね。"),
    _S("ラッキー！　これでバッチリ！"),
    _S("う、う～ん！　わけわかんないよぉ！"),
    _S("何コレ～、いらないよ！"),
    _S("これで、ますます人間から離れてゆく……"),
    _S("どうやら、私はまだ未熟らしい。"),
    _S("私には無縁なものだな。"),
    _S("おぅ、気に入った！　使わせてもらうぜ！"),
    _S("チッ、ちょっと分からねえぜ。"),
    _S("オレ様んじゃねえな。誰かにくれちまいな！"),
    _S("ボクには関係ないです。"),
};
// alphabetical order of the items
u16 g_ItemNameSortKeys[320] = {
#ifdef RETAIL_JP_INT
    225, 178, 27, 25, 26, 32, 277, 205, 163, 68, 40, 21, 269, 86, 152, 191, 84, 121, 24, 296, 159, 231, 232, 67, 99,
    72, 169, 94, 138, 247, 198, 54, 171, 286, 272, 273, 136, 137, 270, 267, 228, 192, 87, 181, 195, 154, 189, 125,
    62, 48, 265, 146, 261, 199, 30, 172, 104, 98, 13, 100, 131, 245, 106, 288, 263, 74, 180, 143, 55, 59, 160, 187,
    43, 243, 239, 120, 278, 124, 56, 234, 185, 276, 96, 285, 196, 109, 227, 148, 52, 200, 36, 90, 113, 49, 176, 97,
    149, 242, 127, 158, 95, 110, 155, 0, 47, 297, 298, 299, 300, 301, 302, 303, 304, 305, 306, 307, 308, 309, 310,
    311, 312, 313, 314, 315, 316, 317, 318, 319, 182, 254, 175, 183, 35, 37, 79, 206, 284, 260, 71, 259, 7, 8, 275,
    9, 289, 262, 253, 73, 135, 133, 167, 76, 264, 212, 46, 83, 38, 246, 91, 218, 53, 3, 60, 6, 174, 144, 238, 22,
    140, 170, 132, 292, 31, 179, 240, 257, 252, 61, 107, 88, 4, 78, 244, 210, 130, 57, 129, 220, 122, 282, 44, 256,
    217, 116, 214, 39, 18, 295, 203, 10, 215, 119, 123, 165, 226, 186, 102, 101, 82, 266, 166, 126, 223, 293, 194,
    103, 202, 50, 34, 224, 77, 51, 153, 249, 114, 201, 274, 42, 209, 11, 75, 216, 291, 81, 236, 213, 108, 233, 89,
    164, 115, 237, 70, 118, 279, 271, 19, 193, 190, 294, 64, 117, 177, 2, 156, 241, 219, 1, 145, 255, 45, 66, 65,
    134, 80, 211, 283, 28, 17, 5, 58, 16, 23, 207, 20, 111, 112, 208, 290, 63, 161, 168, 258, 29, 250, 93, 85, 150,
    188, 222, 15, 142, 151, 41, 147, 221, 139, 92, 229, 69, 184, 204, 105, 235, 33, 268, 281, 230, 287, 12, 157,
    128, 14, 173, 248, 141, 280, 251, 162, 197,
#else
    219, 172, 26, 24, 25, 31, 271, 199, 157, 66, 39, 20, 263, 84, 148, 185, 82, 117, 23, 290, 153, 225, 226, 65, 96,
    70, 163, 92, 134, 241, 192, 52, 165, 280, 266, 267, 132, 133, 264, 261, 222, 186, 85, 175, 189, 150, 183, 121,
    60, 46, 259, 142, 255, 193, 29, 166, 101, 95, 12, 97, 127, 239, 103, 282, 257, 72, 174, 139, 53, 57, 154, 181,
    42, 237, 233, 116, 272, 120, 54, 228, 179, 270, 93, 279, 190, 106, 221, 144, 50, 194, 35, 88, 109, 47, 170, 94,
    145, 236, 123, 291, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303, 304, 305, 306, 307, 308, 309,
    310, 311, 312, 313, 314, 315, 316, 317, 318, 319, 176, 248, 169, 177, 34, 36, 77, 200, 278, 254, 69, 253, 6, 7,
    269, 8, 283, 256, 247, 71, 131, 129, 161, 74, 258, 206, 45, 81, 37, 240, 89, 212, 51, 2, 58, 5, 168, 140, 232,
    21, 136, 164, 128, 286, 30, 173, 234, 251, 246, 59, 104, 86, 3, 76, 238, 204, 126, 55, 125, 214, 118, 276, 43,
    250, 211, 112, 208, 38, 17, 289, 197, 9, 209, 115, 119, 159, 220, 180, 99, 98, 80, 260, 160, 122, 217, 287, 188,
    100, 196, 48, 33, 218, 75, 49, 149, 243, 110, 195, 268, 41, 203, 10, 73, 210, 285, 79, 230, 207, 105, 227, 87,
    158, 111, 231, 68, 114, 273, 265, 18, 187, 184, 288, 62, 113, 171, 1, 151, 235, 213, 0, 141, 249, 44, 64, 63,
    130, 78, 205, 277, 27, 16, 4, 56, 15, 22, 201, 19, 107, 108, 202, 284, 61, 155, 162, 252, 28, 244, 91, 83, 146,
    182, 216, 14, 138, 147, 40, 143, 215, 135, 90, 223, 67, 178, 198, 102, 229, 32, 262, 275, 224, 281, 11, 152, 124,
    13, 167, 242, 137, 274, 245, 156, 191,
#endif
};
#endif
u8 g_MateriaPriority[92] = {
    29, 30, 33, 34, 35, 69, 43, 36, 32, 38, 39, 40, 84, 42, 70, 71, 28, 4, 63, 85, 86, 65, 9, 31, 83, 78, 48, 50, 51,
    54, 56, 57, 59, 60, 61, 80, 15, 16, 5, 53, 62, 45, 58, 79, 72, 1, 2, 3, 89, 10, 11, 18, 12, 13, 14, 19, 20, 21,
    22, 23, 17, 26, 24, 8, 55, 25, 6, 7, 27, 64, 75, 76, 77, 88, 37, 41, 44, 46, 47, 49, 52, 66, 67, 68, 73, 74, 81,
    82, 87, 90, 91, 0,
};
u8 g_CoinTextureTim[] = {
#include "itemmenu/CoinTextureTim.inc"
};
#ifdef ITEM_ONE_COLUMN
#include "../../../retail/itemmenu/labels.inc"
#else
// the tabs, then the ways to arrange
u8 g_ItemMenuLabels[][TAB_LABEL_SIZE] = {
    _S("つかう"),
    _S("せいとん"),
    _S("キーアイテム"),
    _S("じぶんで"),
    _S("フィールド"),
    _S("バトル"),
    _S("なげる"),
    _S("しゅるい"),
    _S("なまえ"),
    _S("おおい"),
    _S("すくない"),
    _S(""),
    _S(""),
};
#endif
s32 g_ItemMenuFlag = 0; // unused in the original
typedef enum {
    ITEM_WND_HEADER = 0,
    ITEM_WND_DESC = 1,
    ITEM_WND_LIST = 2,
    ITEM_WND_ARRANGE = 3,
} ItemMenuWindow;

MenuRect g_ItemMenuWindows[4] = {
    {0, 5, 364, 24},
    {0, 29, 364, 24},
    {0, 49, 364, 172},
    {132, 17, ARRANGE_WIDTH, 106},
};
u8 g_LimitManualOwner[8] = {0, 1, 2, 3, 4, 5, 7, 8}; // character by manual, ITEM_OMNISLASH first
s32 g_ItemMenuSwapStep;
s32 g_ItemMenuSwapColumn;
s32 g_ItemMenuSwapRow;
u8 g_KeyItemList[76];
MenuTable g_ItemMenuWidgets[6]; // by ItemMenuScreen
s32 g_ItemMenuCurrentScreen;
MenuScrollbar g_ItemMenuScrollbar;
s32 g_ItemMenuPanelSlide; // frames until the party panel is in place
u8 g_ItemMenuNotificationText[256];
s32 g_MateriaStealLoot[48];

void PlaySfx(u16 soundEffectId) {
    g_AkaoCmd.opcode = AKAO_PLAY_MENU_SOUND;
    g_AkaoCmd.params[0] = soundEffectId;
    g_AkaoCmd.params[1] = soundEffectId;
    AkaoExec();
}

// Draws the icon of the kind of item (sword, armor...).
void ITEMMENU_DrawItemTypeIcon(x, y, itemId, color)
s16 x;
s16 y;
s32 itemId;
s32 color; // not used
{
    s32 icon;
    if (itemId < INV_TYPE_ITEM_END) {
        icon = ITEM_ICON_ITEM;
    } else if (itemId < INV_TYPE_WEAPON_END) {
        itemId -= INV_TYPE_WEAPON_START;
        if (itemId < WEAPON_INDEX_CLOUD_MAX) {
            icon = ITEM_ICON_SWORD;
        } else if (itemId < WEAPON_INDEX_BARRET_MAX) {
            icon = ITEM_ICON_GUN_ARM;
        } else if (itemId < WEAPON_INDEX_TIFA_MAX) {
            icon = ITEM_ICON_GLOVE;
        } else if (itemId < WEAPON_INDEX_AERIS_MAX) {
            icon = ITEM_ICON_STAFF;
        } else if (itemId < WEAPON_INDEX_RED_XIII_MAX) {
            icon = ITEM_ICON_CLIP;
        } else if (itemId < WEAPON_INDEX_YUFFIE_MAX) {
            icon = ITEM_ICON_SHURIKEN;
        } else if (itemId < WEAPON_INDEX_CAIT_SITH_MAX) {
            icon = ITEM_ICON_MEGAPHONE;
        } else if (itemId < WEAPON_INDEX_VINCENT_MAX) {
            icon = ITEM_ICON_GUN;
        } else {
            icon = ITEM_ICON_SPEAR;
        }
    } else if (itemId < INV_TYPE_ARMOR_END) {
        icon = ITEM_ICON_ARMOR;
    } else {
        icon = ITEM_ICON_ACCESSORY;
    }
    {
        s32 u = ((icon & 1) << 4) | ITEM_ICON_BASE_U;
        s32 v = (((u32)icon >> 1) << 4) + ITEM_ICON_BASE_V;
        SysMenuDrawTexturedRect(x, y, u, v, ITEM_ICON_SIZE, ITEM_ICON_SIZE, ITEM_ICON_CLUT, 0);
    }
}

// Lists the key items the party has, the rest of g_KeyItemList is KEY_ITEM_NONE.
static void BuildKeyItemList(void) {
    s32 i;
    s32 count;

    for (i = 0, count = 0; i < MAX_KEY_ITEMS; i++) {
        if ((Savemap.memory_bank_1[BANK1_KEY_ITEMS + i / 8] >> (i & 7)) & 1) {
            g_KeyItemList[count++] = i;
        }
    }
    for (; count < MAX_KEY_ITEMS; count++) {
        g_KeyItemList[count] = KEY_ITEM_NONE;
    }
}

static void SwapS32(s32* left, s32* right) {
    s32 valRight = *right;
    s32 valLeft = *left;
    *left = valRight;
    *right = valLeft;
}

// Sorts count entries with the two callbacks. The bounds of the parts still to
// be sorted are on a stack; the smaller part is done first. Returns 0 if the
// stack overflows.
static s32 Quicksort(u16* items, u32 count, SortCmp cmp, SortSwap swap) {
    u32 lows[64];
    u32 highs[64];
    u32 lo;
    u32 i;
    u32 j;
    u32 depth;

    if (count < 2) {
        return 1;
    }
    depth = 0;
    lows[0] = 0;
    highs[0] = count - 1;
    while (depth != -1) {
        lo = lows[depth];
        i = lo + 1;
        j = highs[depth];
        count = j;
        while (i < j) {
            while (cmp(i, lo, &items) <= 0) {
                i++;
                if (i >= j) {
                    break;
                }
            }
            while (j >= i && cmp(lo, j, &items) <= 0) {
                j--;
            }
            if (i < j) {
                swap(i++, j--, &items);
            }
        }
        if (cmp(lo, j, &items) > 0) {
            swap(lo, j, &items);
        }
        if (j > lo) {
            j--;
        }
        if (lo < j && i < count && j - lo < count - i) {
            SwapS32(&j, &count);
            SwapS32(&lo, &i);
        }
        if (j > lo) {
            lows[depth] = lo;
            highs[depth] = j;
            depth++;
        }
        if (count > i) {
            lows[depth] = i;
            highs[depth] = count;
            depth++;
        }
        if (depth >= 64) {
            return 0;
        }
        depth--;
    }
    return 1;
}

static void SwapU16(u16* left, u16* right) {
    u16 valRight = *right;
    u16 valLeft = *left;
    *left = valRight;
    *right = valLeft;
}

// Returns the sign of value: -1, 0, or 1.
static s32 Sign(s32 value) {
    if (value != 0) {
        if (value < 0) {
            return -1;
        }
        return 1;
    }
    return 0;
}

// Sort comparator for the "Type" arrange option: orders inventory slots slotA
// and slotB by item id (low 9 bits; the item id space is grouped by type).
static s32 CompareItemsByType(s16 slotA, s16 slotB, u16** items) {
    u16 itemA = (*items)[slotA];
    u16 itemB = (*items)[slotB];
    return Sign(INV_ID(itemA) - INV_ID(itemB));
}

// Sort comparator for the "Most" arrange option: orders inventory slots by
// quantity (high 7 bits) descending, sending empty slots last.
static s32 CompareItemsByMost(s16 slotA, s16 slotB, u16** items) {
    s32 qtyA;
    s32 qtyB;
    u16 itemB;
    u16 itemA = (*items)[slotA];
    if (itemA == INV_EMPTY) {
        qtyA = 0;
    } else {
        qtyA = INV_COUNT(itemA);
    }
    itemB = (*items)[slotB];
    qtyB = INV_COUNT(itemB);
    if (itemB == INV_EMPTY) {
        qtyB = 0;
    }
    return Sign(qtyB - qtyA);
}

// Sort comparator for the "Least" arrange option: orders inventory slots by
// quantity (high 7 bits) ascending, sending empty slots to the end.
static s32 CompareItemsByLeast(s16 slotA, s16 slotB, u16** items) {
    u16 itemA = (*items)[slotA];
    s32 qtyA = (itemA == INV_EMPTY) ? SORT_KEY_EMPTY_SLOT : INV_COUNT(itemA);
    u16 itemB = (*items)[slotB];
    s32 qtyB = (itemB == INV_EMPTY) ? SORT_KEY_EMPTY_SLOT : INV_COUNT(itemB);
    return Sign(qtyA - qtyB);
}

// Sort comparator for the "Name" arrange option: orders inventory slots by a
// per-item sort-order table, sending empty slots to the end.
static s32 CompareItemsByName(s16 slotA, s16 slotB, u16** items) {
    u16 itemA = (*items)[slotA];
    s16 sortKeyA;
    u16 itemB;
    s16 sortKeyB;
    if (itemA == INV_EMPTY) {
        sortKeyA = SORT_KEY_EMPTY_SLOT;
    } else {
        sortKeyA = g_ItemNameSortKeys[INV_ID(itemA)];
    }
    itemB = (*items)[slotB];
    if (itemB == INV_EMPTY) {
        sortKeyB = SORT_KEY_EMPTY_SLOT;
    } else {
        sortKeyB = g_ItemNameSortKeys[INV_ID(itemB)];
    }
    return Sign(sortKeyA - sortKeyB);
}

// Sort comparator for the "Field" arrange option: groups items usable in the
// field (restrict flag 0x4) ahead of others; empty slots sort last.
static s32 CompareItemsByField(s16 slotA, s16 slotB, u16** items) {
    u16 itemA = (*items)[slotA];
    s32 priorityA;
    u16 itemB;
    s32 priorityB;
    if (itemA == INV_EMPTY) {
        priorityA = 0;
    } else {
        priorityA = (SysMenuGetInventoryRestrictionMask(INV_ID(itemA)) & ITEM_RESTRICT_FIELD) ? 1 : 2;
    }
    itemB = (*items)[slotB];
    if (itemB == INV_EMPTY) {
        priorityB = 0;
    } else {
        priorityB = (SysMenuGetInventoryRestrictionMask(INV_ID(itemB)) & ITEM_RESTRICT_FIELD) ? 1 : 2;
    }
    return Sign(priorityB - priorityA);
}

// Sort comparator for the "Battle" arrange option: groups items usable in
// battle (restrict flag 0x2) ahead of others; empty slots sort last.
static s32 CompareItemsByBattle(s16 slotA, s16 slotB, u16** items) {
    u16 itemA = (*items)[slotA];
    s32 priorityA;
    u16 itemB;
    s32 priorityB;
    if (itemA == INV_EMPTY) {
        priorityA = 0;
    } else {
        priorityA = (SysMenuGetInventoryRestrictionMask(INV_ID(itemA)) & ITEM_RESTRICT_BATTLE) ? 1 : 2;
    }
    itemB = (*items)[slotB];
    if (itemB == INV_EMPTY) {
        priorityB = 0;
    } else {
        priorityB = (SysMenuGetInventoryRestrictionMask(INV_ID(itemB)) & ITEM_RESTRICT_BATTLE) ? 1 : 2;
    }
    return Sign(priorityB - priorityA);
}

// Sort comparator for the "Throw" arrange option: groups throwable items
// (restrict flag 0x8) ahead of others; empty slots sort last.
static s32 CompareItemsByThrow(s16 slotA, s16 slotB, u16** items) {
    u16 itemA = (*items)[slotA];
    s32 priorityA;
    u16 itemB;
    s32 priorityB;
    if (itemA == INV_EMPTY) {
        priorityA = 0;
    } else {
        priorityA = (SysMenuGetInventoryRestrictionMask(INV_ID(itemA)) & ITEM_RESTRICT_THROW) ? 1 : 2;
    }
    itemB = (*items)[slotB];
    if (itemB == INV_EMPTY) {
        priorityB = 0;
    } else {
        priorityB = (SysMenuGetInventoryRestrictionMask(INV_ID(itemB)) & ITEM_RESTRICT_THROW) ? 1 : 2;
    }
    return Sign(priorityB - priorityA);
}

static void SwapItemSlots(s16 slotA, s16 slotB, u16** items) { SwapU16(&(*items)[slotA], &(*items)[slotB]); }

// The "Arrange" command: sorts the inventory. "Customize" swaps by hand instead.
static void ArrangeItems(s32 mode) {
    switch (mode) {
    case ITEM_ARRANGE_CUSTOMIZE:
        break;
    case ITEM_ARRANGE_FIELD:
        Quicksort(Savemap.inventory, MAX_INVENTORY_COUNT, (SortCmp)CompareItemsByField, (SortSwap)SwapItemSlots);
        break;
    case ITEM_ARRANGE_BATTLE:
        Quicksort(Savemap.inventory, MAX_INVENTORY_COUNT, (SortCmp)CompareItemsByBattle, (SortSwap)SwapItemSlots);
        break;
    case ITEM_ARRANGE_THROW:
        Quicksort(Savemap.inventory, MAX_INVENTORY_COUNT, (SortCmp)CompareItemsByThrow, (SortSwap)SwapItemSlots);
        break;
    case ITEM_ARRANGE_TYPE:
        Quicksort(Savemap.inventory, MAX_INVENTORY_COUNT, (SortCmp)CompareItemsByType, (SortSwap)SwapItemSlots);
        break;
    case ITEM_ARRANGE_NAME:
        Quicksort(Savemap.inventory, MAX_INVENTORY_COUNT, (SortCmp)CompareItemsByName, (SortSwap)SwapItemSlots);
        break;
    case ITEM_ARRANGE_MOST:
        Quicksort(Savemap.inventory, MAX_INVENTORY_COUNT, (SortCmp)CompareItemsByMost, (SortSwap)SwapItemSlots);
        break;
    case ITEM_ARRANGE_LEAST:
        Quicksort(Savemap.inventory, MAX_INVENTORY_COUNT, (SortCmp)CompareItemsByLeast, (SortSwap)SwapItemSlots);
        break;
    }
}

void ITEMMENU_Init(void) {
    g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_USE;
    SysMenuSetCursorMovement(&g_ItemMenuWidgets[ITEMMENU_SCREEN_SELECTOR], 0, 0, 3, 1, 0, 0, 3, 1, 0, 0, 1, 0, 0);
    SysMenuSetCursorMovement(&g_ItemMenuWidgets[ITEMMENU_SCREEN_USE], 0, 0, ITEM_COLUMNS, 10, 0, 0, ITEM_COLUMNS,
                             ITEM_ROWS, 0, 0, ITEM_COLUMNS == 1 ? 0 : 2, 0, 0);
    SysMenuSetCursorMovement(&g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED], 0, 0, 1, 3, 0, 0, 1, 3, 0, 0, 0, 1, 0);
    BuildKeyItemList();
}

static s32 IsCharacterHpFull(s32 charId) { return g_ActiveCharacters[charId].maxHp == g_ActiveCharacters[charId].hp; }

static s32 IsCharacterMpFull(s32 charId) { return g_ActiveCharacters[charId].maxMp == g_ActiveCharacters[charId].mp; }

// True if the character knows every limit but the one from a manual.
static s32 HasLearnedAllLimits(s32 charId) {
    s32 mask;
    s32 i;
    for (i = 0, mask = 0; i < NUM_LIMIT_SLOTS; i++) {
        if (SysGetLimitCmdId(charId, i) != LIMIT_CMD_NONE) {
            mask |= 1 << i;
        }
    }
    mask &= ~LIMIT_FINAL;
    return (Savemap.party[charId].limit_learn ^ mask) == 0;
}

// Restriction flags of an item in this place: the Tent and the Save Crystal
// can't be used everywhere.
static s32 GetItemUseFlagsContext(s32 itemId) {
    s32 flags = SysMenuGetInventoryRestrictionMask(itemId);
    if (itemId != ITEM_TENT) {
        if (itemId == ITEM_SAVE_CRYSTAL) {
            if (!(Savemap.memory_bank_4[BANK4_SAVE_CRYSTAL_FLAGS] & SAVE_CRYSTAL_USABLE_FLAG)) {
                flags |= ITEM_RESTRICT_FIELD;
            }
        }
    } else {
        if (g_MenuLocationFlags & MENU_LOCK_SAVE) {
            flags |= ITEM_RESTRICT_FIELD;
        }
    }
    return flags;
}

static void SetNotificationText(u8* text) {
    s32 i;

    for (i = 0; i < NOTIFICATION_TEXT_SIZE; i++) {
        g_ItemMenuNotificationText[i] = *text++;
    }
}

static inline s32 ItemRowY(s32 screen, s32 y) { return g_ItemMenuWidgets[screen].scrollAnimY * 4 + y; }
#ifdef ITEM_ONE_COLUMN
#define DrawItemLabel SysMenuDrawString
static inline s32 ArrangeRowY(s32 row) { return row * 12 + 6; }
#else
#define DrawItemLabel SysMenuDraw8widthFont
static inline s32 ArrangeRowY(s32 row) { return row * 12 + 8; }
#endif

// s32 return required for matching codegen (original omitted return type).
s32 ITEMMENU_Update(s32 frame) {
    MenuRect panel;
    RECT rect;
    s32 i, j, k, id, color, n, x, w, ok;
    s32 ch;
    u8 v;
    s32 fury;
    u16 item;
    const char* s;
    s32 y4;

    SysMenuDrawMenuList(g_MenuRenderBufferIndex);
    if (g_ItemMenuCurrentScreen == ITEMMENU_SCREEN_ITEM_SELECTED) {
#ifdef ITEM_ONE_COLUMN
        x = 0;
#else
        if (g_ItemMenuWidgets[ITEMMENU_SCREEN_USE].column == 0) {
            x = g_ItemMenuPanelSlide * 36 + 182;
        } else {
            x = -(g_ItemMenuPanelSlide * 36);
        }
#endif
        if (g_ItemMenuPanelSlide == 0) {
            s32 it = INV_ID(Savemap.inventory[ITEM_CELL(g_ItemMenuWidgets[ITEMMENU_SCREEN_USE])]);
            if (it == ITEM_MEGALIXIR || it == ITEM_TENT) {
                SysMenuDrawCursor(x, (frame % 3) * 56 + 75);
            } else {
                SysMenuDrawCursor(x, g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row * 56 + 75);
            }
        }
#ifndef ITEM_ONE_COLUMN
        for (i = 0; i < NUM_PARTY; i++) {
            if (Savemap.partyID[i] != CHAR_EMPTY) {
                SysMenuDrawPartyStatus(x + 80, i * 56 + 59, i);
                SysMenuDrawAvatar(x + 22, i * 56 + 54, 48, 48, 0, PARTY_PORTRAIT_V(i), 48, 48, PARTY_PORTRAIT_CLUT(i), 0);
                setRECT(&rect, 0, 0, 256, 256);
                SysMenuSetDrawMode(0, 1, MENU_TPAGE(3), &rect);
            }
        }
        SysMenuSetWindowRect(&panel, x, 50, 170, 171);
        SysMenuDrawWindow(&panel);
#endif
        if (frame & 2) {
            SysMenuDrawCursor(ITEM_CURSOR_X(g_ItemMenuWidgets[ITEMMENU_SCREEN_USE]),
                              g_ItemMenuWidgets[ITEMMENU_SCREEN_USE].row * 16 + 60);
        }
        if (g_ItemMenuPanelSlide != 0) {
            g_ItemMenuPanelSlide--;
        }
    }
    SysMenuDebugMark(0x80);
    switch (g_ItemMenuCurrentScreen) {
    case ITEMMENU_SCREEN_SELECTOR:
        SysMenuDrawCursor(g_ItemMenuWidgets[ITEMMENU_SCREEN_SELECTOR].column * TAB_WIDTH + 8, 12);
        break;
    case ITEMMENU_SCREEN_USE:
        if (frame & 2) {
            SysMenuDrawCursor(g_ItemMenuWidgets[ITEMMENU_SCREEN_SELECTOR].column * TAB_WIDTH + 8, 12);
        }
        SysMenuDrawCursor(ITEM_CURSOR_X(g_ItemMenuWidgets[ITEMMENU_SCREEN_USE]),
                          g_ItemMenuWidgets[ITEMMENU_SCREEN_USE].row * 16 + 60);
        id = ITEM_CELL(g_ItemMenuWidgets[ITEMMENU_SCREEN_USE]);
        item = Savemap.inventory[id];
        if (item != INV_EMPTY) {
            SysMenuDrawString(16, 35, SysKernGetString(KERNEL_TEXT_ITEM, INV_ID(item), KERNEL_DESCRIPTION), TEXT_WHITE);
        }
        break;
    case ITEMMENU_SCREEN_ITEM_SELECTED:
        if (frame & 2) {
            SysMenuDrawCursor(g_ItemMenuWidgets[ITEMMENU_SCREEN_SELECTOR].column * TAB_WIDTH + 8, 12);
        }
        id = ITEM_CELL(g_ItemMenuWidgets[ITEMMENU_SCREEN_USE]);
        item = Savemap.inventory[id];
        if (item != INV_EMPTY) {
            SysMenuDrawString(16, 35, SysKernGetString(KERNEL_TEXT_ITEM, INV_ID(item), KERNEL_DESCRIPTION), TEXT_WHITE);
        }
        break;
    case ITEMMENU_SCREEN_KEY_ITEMS:
        if (frame & 2) {
            SysMenuDrawCursor(g_ItemMenuWidgets[ITEMMENU_SCREEN_SELECTOR].column * TAB_WIDTH + 8, 12);
        }
        SysMenuDrawCursor(g_ItemMenuWidgets[ITEMMENU_SCREEN_KEY_ITEMS].column * 166 + 3,
                          g_ItemMenuWidgets[ITEMMENU_SCREEN_KEY_ITEMS].row * 16 + 60);
        id = CURSOR_CELL(g_ItemMenuWidgets[ITEMMENU_SCREEN_KEY_ITEMS]);
        if (g_KeyItemList[id] != KEY_ITEM_NONE) {
            SysMenuDrawString(16, 35, SysKernGetString(KERNEL_TEXT_KEY_ITEM, g_KeyItemList[id], KERNEL_DESCRIPTION),
                              TEXT_WHITE);
        }
        break;
    case ITEMMENU_SCREEN_ARRANGE_SELECT:
        if (frame & 2) {
            SysMenuDrawCursor(g_ItemMenuWidgets[ITEMMENU_SCREEN_SELECTOR].column * TAB_WIDTH + 8, 12);
        }
        y4 = g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_SELECT].row * 12 + 8;
        SysMenuDrawCursor(g_ItemMenuWindows[ITEM_WND_ARRANGE].x - 18, g_ItemMenuWindows[ITEM_WND_ARRANGE].y + y4);
        for (i = 0; i < 8; i++) {
            s32 yy = ArrangeRowY(i);
            DrawItemLabel(g_ItemMenuWindows[ITEM_WND_ARRANGE].x + 8, g_ItemMenuWindows[ITEM_WND_ARRANGE].y + yy, g_ItemMenuLabels[NUM_ITEM_TABS + i],
                          TEXT_WHITE);
        }
        setRECT(&rect, 0, 0, 256, 256);
        SysMenuSetDrawMode(0, 1, MENU_TPAGE(3), &rect);
        SysMenuDrawWindow(&g_ItemMenuWindows[ITEM_WND_ARRANGE]);
        break;
    case ITEMMENU_SCREEN_ARRANGE_CUSTOM:
        if (frame & 2) {
            SysMenuDrawCursor(g_ItemMenuWidgets[ITEMMENU_SCREEN_SELECTOR].column * TAB_WIDTH + 8, 12);
        }
        id = ITEM_CELL(g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_CUSTOM]);
        item = Savemap.inventory[id];
        if (item != INV_EMPTY) {
            SysMenuDrawString(16, 35, SysKernGetString(KERNEL_TEXT_ITEM, INV_ID(item), KERNEL_DESCRIPTION), TEXT_WHITE);
        }
        break;
    }
    SysMenuDebugMark(8);
#ifdef ITEM_ONE_COLUMN
    setRECT(&rect, 0, 0, 256, 256);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(3), &rect);
    if (g_ItemMenuWidgets[ITEMMENU_SCREEN_SELECTOR].column != KEY_ITEMS_MENU_SELECTED) {
        for (i = 0; i < NUM_PARTY; i++) {
            if (Savemap.partyID[i] != CHAR_EMPTY) {
                SysMenuDrawPartyStatus(80, i * 56 + 59, i);
                SysMenuDrawAvatar(22, i * 56 + 54, 48, 48, 0, PARTY_PORTRAIT_V(i), 48, 48, PARTY_PORTRAIT_CLUT(i), 0);
                setRECT(&rect, 0, 0, 256, 256);
                SysMenuSetDrawMode(0, 1, MENU_TPAGE(3), &rect);
            }
        }
        SysMenuSetWindowRect(&panel, 0, 50, 170, 171);
        SysMenuDrawWindow(&panel);
    }
#endif
    for (k = 0; k < 3; k++) {
        DrawItemLabel(k * TAB_WIDTH + 34, 13, g_ItemMenuLabels[k], TEXT_WHITE);
    }
#ifndef ITEM_ONE_COLUMN
    setRECT(&rect, 0, 0, 256, 256);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(3), &rect);
#endif
    setRECT(&rect, 0, 0, 364, 224);
    SysMenuSetDrawenv(&g_MenuDrawEnvs[g_MenuRenderBufferIndex], &rect);
    if (g_ItemMenuWidgets[ITEMMENU_SCREEN_SELECTOR].column != KEY_ITEMS_MENU_SELECTED) {
        if (g_ItemMenuCurrentScreen == ITEMMENU_SCREEN_ARRANGE_CUSTOM) {
            if (g_ItemMenuSwapStep != 0 && (frame & 2)) {
                s32 y = (g_ItemMenuSwapRow - g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_CUSTOM].rowOffset) * 16 +
                        g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_CUSTOM].scrollAnimY * 4;
                if (y >= -11 && y < 260) {
#ifdef ITEM_ONE_COLUMN
                    SysMenuDrawCursor(165, y + 56);
#else
                    SysMenuDrawCursor(g_ItemMenuSwapColumn * 166 - 1, y + 56);
#endif
                }
            }
            SysMenuDrawCursor(ITEM_CURSOR_X(g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_CUSTOM]),
                              g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_CUSTOM].row * 16 + 60);
            w = ITEMMENU_SCREEN_ARRANGE_CUSTOM;
        } else {
            w = ITEMMENU_SCREEN_USE;
        }
        g_ItemMenuScrollbar.visibleRows = 10;
        g_ItemMenuScrollbar.totalRows = ITEM_ROWS;
        g_ItemMenuScrollbar.topRow = g_ItemMenuWidgets[w].rowOffset;
        g_ItemMenuScrollbar.track.x = 352;
        g_ItemMenuScrollbar.track.y = 53;
        g_ItemMenuScrollbar.track.w = 10;
        g_ItemMenuScrollbar.track.h = 165;
        SysMenuDrawScrollbar(&g_ItemMenuScrollbar);
        n = 10;
        if (g_ItemMenuWidgets[w].scrolling != 0) {
            n = 11;
        }
        SysMenuDebugMark(9);
#ifdef ITEM_ONE_COLUMN
        for (k = 0; k < n; k++) {
            u16 item;
            x = g_ItemMenuWidgets[w].rowOffset + k;
            item = Savemap.inventory[x];
            if (item != INV_EMPTY) {
                s32 y;
                id = INV_ID(item);
                color = (GetItemUseFlagsContext(id) & ITEM_RESTRICT_FIELD) == 0 ? TEXT_WHITE : TEXT_GREY;
                y = k * 16;
                s = SysKernGetString(KERNEL_TEXT_ITEM, id, KERNEL_NAME);
                SysMenuDrawString(214, y + ItemRowY(w, 58), s, color);
            }
        }
        for (k = 0; k < n; k++) {
            u16 item;
            x = g_ItemMenuWidgets[w].rowOffset + k;
            item = Savemap.inventory[x];
            if (item != INV_EMPTY) {
                s32 count = INV_COUNT(item);
                id = INV_ID(item);
                color = (GetItemUseFlagsContext(id) & ITEM_RESTRICT_FIELD) == 0 ? TEXT_WHITE : TEXT_GREY;
                ITEMMENU_DrawItemTypeIcon(196, k * 16 + ItemRowY(w, 56), id, 0);
                SysMenuDrawSingleFontLetter(319, k * 16 + ItemRowY(w, 60), FONT_TIMES, color);
                SysMenuDrawDigitsWithoutLeadingZeroes(320, k * 16 + ItemRowY(w, 59), count, 3, color);
            }
        }
#else
        for (k = 0; k < n; k++) {
            x = (g_ItemMenuWidgets[w].rowOffset + k) * 2;
            for (j = 0; j < 2; j++) {
                u16 item = Savemap.inventory[x + j];
                if (item != INV_EMPTY) {
                    s32 y;
                    id = INV_ID(item);
                    color = (GetItemUseFlagsContext(id) & ITEM_RESTRICT_FIELD) == 0 ? TEXT_WHITE : TEXT_GREY;
                    y = k * 16;
                    s = SysKernGetString(KERNEL_TEXT_ITEM, id, KERNEL_NAME);
                    SysMenuDrawString(j * 166 + 48, y + ItemRowY(w, 58), s, color);
                }
            }
        }
        for (k = 0; k < n; k++) {
            x = (g_ItemMenuWidgets[w].rowOffset + k) * 2;
            for (j = 0; j < 2; j++) {
                u16 item = Savemap.inventory[x + j];
                if (item != INV_EMPTY) {
                    s32 count = INV_COUNT(item);
                    id = INV_ID(item);
                    color = (GetItemUseFlagsContext(id) & ITEM_RESTRICT_FIELD) == 0 ? TEXT_WHITE : TEXT_GREY;
                    ITEMMENU_DrawItemTypeIcon(j * 166 + 30, k * 16 + ItemRowY(w, 56), id, 0);
                    SysMenuDrawSingleFontLetter(j * 166 + 141, k * 16 + ItemRowY(w, 60), FONT_TIMES, color);
                    SysMenuDrawDigitsWithoutLeadingZeroes(j * 166 + 142, k * 16 + ItemRowY(w, 59), count, 3, color);
                }
            }
        }
#endif
    } else {
        g_ItemMenuScrollbar.visibleRows = 10;
        g_ItemMenuScrollbar.totalRows = 32;
        g_ItemMenuScrollbar.topRow = g_ItemMenuWidgets[ITEMMENU_SCREEN_KEY_ITEMS].rowOffset;
        g_ItemMenuScrollbar.track.x = 352;
        g_ItemMenuScrollbar.track.y = 53;
        g_ItemMenuScrollbar.track.w = 10;
        g_ItemMenuScrollbar.track.h = 165;
        SysMenuDrawScrollbar(&g_ItemMenuScrollbar);
        SysMenuDebugMark(9);
        for (k = 0; k < 12; k++) {
            x = (g_ItemMenuWidgets[ITEMMENU_SCREEN_KEY_ITEMS].rowOffset + k) * 2;
            for (j = 0; j < 2; j++) {
                id = x + j;
                if (g_KeyItemList[id] != KEY_ITEM_NONE) {
                    s32 y = k * 16;
                    s = SysKernGetString(KERNEL_TEXT_KEY_ITEM, g_KeyItemList[id], KERNEL_NAME);
                    SysMenuDrawString(j * 166 + 32, y + ItemRowY(ITEMMENU_SCREEN_KEY_ITEMS, 58), s, TEXT_WHITE);
                }
            }
        }
    }
    setRECT(&rect, 0, 53, 364, 165);
    SysMenuSetDrawenv(&g_MenuDrawEnvs[g_MenuRenderBufferIndex], &rect);
    for (i = 0; i < 3; i++) {
        SysMenuDrawWindow(&g_ItemMenuWindows[i]);
    }
    if (SysMenuGetMenuListState() != MENU_LIST_CLOSED) {
        return;
    }
    SysMenuHandleButtons(&g_ItemMenuWidgets[g_ItemMenuCurrentScreen]);
    switch (g_ItemMenuCurrentScreen) {
    case ITEMMENU_SCREEN_SELECTOR:
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            PlaySfx(SFX_MENU_CURSOR_MOVE);
            switch (g_ItemMenuWidgets[ITEMMENU_SCREEN_SELECTOR].column) {
            case USE_ITEM_MENU_SELECTED:
                g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_USE;
                break;
            case ARRANGE_MENU_SELECTED:
                SysMenuSetCursorMovement(&g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_SELECT], 0, 0, 1, 8, 0, 0, 1, 8, 0,
                                         0, 0, 1, 0);
                g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_ARRANGE_SELECT;
                break;
            case KEY_ITEMS_MENU_SELECTED:
                SysMenuSetCursorMovement(&g_ItemMenuWidgets[ITEMMENU_SCREEN_KEY_ITEMS], 0, 0, 2, 10, 0, 0, 2, 32, 0, 0,
                                         2, 0, 0);
                g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_KEY_ITEMS;
                break;
            }
        } else if (g_Pad0KeysRepeat & PAD_CROSS) {
            PlaySfx(SFX_MENU_BACK);
            SysMenuSetMenuListAnimation(MENU_LIST_CLOSE, 0);
            SysMenuLoadMenuFileById(MENU_FILE_MAIN);
        }
        break;
    case ITEMMENU_SCREEN_USE:
        if (g_ItemMenuWidgets[ITEMMENU_SCREEN_USE].scrolling == 0) {
            if (g_Pad0KeysPressed & PAD_CIRCLE) {
                u16 item;
                id = ITEM_CELL(g_ItemMenuWidgets[ITEMMENU_SCREEN_USE]);
                item = Savemap.inventory[id];
                if (item != INV_EMPTY) {
                    id = INV_ID(item);
                    if (!(GetItemUseFlagsContext(id) & ITEM_RESTRICT_FIELD)) {
                        switch (id) {
#ifdef ITEM_ONE_COLUMN
                        case ITEM_EARTH_HARP:
                            // Left over from tests: Cait Sith and Vincent start again with a full limit gauge
                            PlaySfx(SFX_MENU_APPLY);
                            Savemap.party[CHAR_CAITSITH].level = 1;
                            Savemap.party[CHAR_CAITSITH].limit_level = 1;
                            Savemap.party[CHAR_CAITSITH].char_id = CHAR_CAITSITH;
                            Savemap.party[CHAR_CAITSITH].limit_charge = 0xFF;
                            Savemap.party[CHAR_CAITSITH].exp = 0xFFFFFF;
                            Savemap.party[CHAR_VINCENT].level = 1;
                            Savemap.party[CHAR_VINCENT].char_id = CHAR_VINCENT;
                            Savemap.party[CHAR_VINCENT].limit_level = 1;
                            Savemap.party[CHAR_VINCENT].limit_charge = 0xFF;
                            Savemap.party[CHAR_VINCENT].exp = 0xFFFFFF;
                            break;
#endif
                        case ITEM_SAVE_CRYSTAL:
                            PlaySfx(SFX_MENU_APPLY);
                            Savemap.memory_bank_4[BANK4_SAVE_CRYSTAL_FLAGS] |= SAVE_CRYSTAL_USED_FLAG;
                            SysMenuSetMenuListAnimation(MENU_LIST_CLOSE, MENU_FILE_MAIN);
                            SysMenuLoadMenuFileById(MENU_FILE_MAIN);
                            SysMenuClose();
                            break;
                        default:
                            PlaySfx(SFX_MENU_CURSOR_MOVE);
                            g_ItemMenuPanelSlide = ITEM_PANEL_FRAMES;
                            g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_ITEM_SELECTED;
                            break;
                        }
                    } else {
                        PlaySfx(SFX_MENU_BAD);
                    }
                } else {
                    PlaySfx(SFX_MENU_BAD);
                }
            } else if (g_Pad0KeysPressed & PAD_CROSS) {
                PlaySfx(SFX_MENU_BACK);
                g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_SELECTOR;
            }
        }
        break;
    case ITEMMENU_SCREEN_ITEM_SELECTED:
        if (g_ItemMenuPanelSlide != 0) {
            break;
        }
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            id = INV_ID(Savemap.inventory[ITEM_CELL(g_ItemMenuWidgets[ITEMMENU_SCREEN_USE])]);
            ch = Savemap.partyID[g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row];
            if (ch == CHAR_EMPTY && id != ITEM_MEGALIXIR && id != ITEM_TENT) {
                PlaySfx(SFX_MENU_BAD);
                break;
            }
            switch (id) {
            case ITEM_HYPER:
                v = Savemap.party[ch].status_flags;
                if (!(v & STATUS_FURY)) {
                    if (!(v & STATUS_SADNESS)) {
                        Savemap.party[ch].status_flags = v | STATUS_FURY;
                    } else {
                        Savemap.party[ch].status_flags = v & ~STATUS_SADNESS;
                    }
                    PlaySfx(SFX_MENU_APPLY);
                    SysMenuRemoveItem(id | INV_STACK(1));
                    if ((u16)SysMenuSearchItem(id) != INV_EMPTY) {
                        return;
                    }
                    g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_USE;
                    return;
                } else {
                    PlaySfx(SFX_MENU_BAD);
                }
                break;
            case ITEM_TRANQUILIZER:
                v = Savemap.party[ch].status_flags;
                fury = v & STATUS_FURY;
                if (fury || !(v & STATUS_SADNESS)) {
                    if (fury) {
                        Savemap.party[ch].status_flags = v & ~STATUS_FURY;
                    } else {
                        Savemap.party[ch].status_flags = v | STATUS_SADNESS;
                    }
                    PlaySfx(SFX_MENU_APPLY);
                    SysMenuRemoveItem(id | INV_STACK(1));
                    if ((u16)SysMenuSearchItem(id) != INV_EMPTY) {
                        return;
                    }
                    g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_USE;
                    return;
                } else {
                    PlaySfx(SFX_MENU_BAD);
                }
                break;
            case ITEM_OMNISLASH:
            case ITEM_CATASTROPHE:
            case ITEM_FINAL_HEAVEN:
            case ITEM_GREAT_GOSPEL:
            case ITEM_COSMO_MEMORY:
            case ITEM_ALL_CREATION:
            case ITEM_CHAOS:
            case ITEM_HIGHWIND:
                if (ch == g_LimitManualOwner[id - ITEM_OMNISLASH]) {
                    if (HasLearnedAllLimits(ch) != 0) {
                        PlaySfx(SFX_MENU_SET);
                        Savemap.party[g_LimitManualOwner[id - ITEM_OMNISLASH]].limit_learn |= LIMIT_FINAL;
                        SysMenuRemoveItem(id | INV_STACK(1));
                        if ((u16)SysMenuSearchItem(id) == INV_EMPTY) {
                            g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_USE;
                        }
                        SetNotificationText(
                            g_LimitManualText[(id - ITEM_OMNISLASH) * NUM_LIMIT_MANUAL_TEXTS + LIMIT_MANUAL_LEARNED]);
                        SysMenuRequestAddWindow(g_ItemMenuNotificationText, TEXT_WHITE);
                    } else {
                        SetNotificationText(
                            g_LimitManualText[(id - ITEM_OMNISLASH) * NUM_LIMIT_MANUAL_TEXTS + LIMIT_MANUAL_TOO_EARLY]);
                        SysMenuRequestAddWindow(g_ItemMenuNotificationText, TEXT_WHITE);
                        PlaySfx(SFX_MENU_BAD);
                    }
                } else {
                    if (ch == CHAR_CAITSITH) {
                        SetNotificationText(g_LimitManualText[8 * NUM_LIMIT_MANUAL_TEXTS]);
                    } else {
                        SetNotificationText(g_LimitManualText[(ch >= CHAR_CAITSITH ? (ch - 1) * NUM_LIMIT_MANUAL_TEXTS
                                                                                   : ch * NUM_LIMIT_MANUAL_TEXTS) +
                                                              LIMIT_MANUAL_WRONG_CHARACTER]);
                    }
                    SysMenuRequestAddWindow(g_ItemMenuNotificationText, TEXT_WHITE);
                    PlaySfx(SFX_MENU_BAD);
                }
                break;
            case ITEM_POWER_SOURCE:
            case ITEM_GUARD_SOURCE:
            case ITEM_MAGIC_SOURCE:
            case ITEM_MIND_SOURCE:
            case ITEM_SPEED_SOURCE:
            case ITEM_LUCK_SOURCE:
                switch (id) {
                case ITEM_POWER_SOURCE:
                    if (Savemap.party[ch].strength_bonus >= 255) {
                        PlaySfx(SFX_MENU_BAD);
                        return;
                    }
                    Savemap.party[ch].strength_bonus++;
                    break;
                case ITEM_GUARD_SOURCE:
                    if (Savemap.party[ch].vitality_bonus >= 255) {
                        PlaySfx(SFX_MENU_BAD);
                        return;
                    }
                    Savemap.party[ch].vitality_bonus++;
                    break;
                case ITEM_MAGIC_SOURCE:
                    if (Savemap.party[ch].magic_bonus >= 255) {
                        PlaySfx(SFX_MENU_BAD);
                        return;
                    }
                    Savemap.party[ch].magic_bonus++;
                    break;
                case ITEM_MIND_SOURCE:
                    if (Savemap.party[ch].spirit_bonus >= 255) {
                        PlaySfx(SFX_MENU_BAD);
                        return;
                    }
                    Savemap.party[ch].spirit_bonus++;
                    break;
                case ITEM_SPEED_SOURCE:
                    if (Savemap.party[ch].dexterity_bonus >= 255) {
                        PlaySfx(SFX_MENU_BAD);
                        return;
                    }
                    Savemap.party[ch].dexterity_bonus++;
                    break;
                case ITEM_LUCK_SOURCE:
                    if (Savemap.party[ch].luck_bonus >= 255) {
                        PlaySfx(SFX_MENU_BAD);
                        return;
                    }
                    Savemap.party[ch].luck_bonus++;
                    break;
                }
                PlaySfx(SFX_MENU_APPLY);
                SysInitPlayerStatFromEquip(g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row);
                SysInitPlayerStatFromMateria((u8)g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row);
                SysMenuRemoveItem(id | INV_STACK(1));
                if ((u16)SysMenuSearchItem(id) != INV_EMPTY) {
                    return;
                }
                g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_USE;
                return;
            case ITEM_POTION:
                if (IsCharacterHpFull(g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row) == 0 &&
                    g_ActiveCharacters[g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row].hp != 0) {
                    PlaySfx(SFX_MENU_APPLY);
                    SystemMenuAddHpByPartyId(g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row, 100);
                    SysMenuRemoveItem(id | INV_STACK(1));
                    if ((u16)SysMenuSearchItem(id) != INV_EMPTY) {
                        return;
                    }
                    g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_USE;
                    return;
                } else {
                    PlaySfx(SFX_MENU_BAD);
                }
                break;
            case ITEM_HI_POTION:
                if (IsCharacterHpFull(g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row) == 0 &&
                    g_ActiveCharacters[g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row].hp != 0) {
                    PlaySfx(SFX_MENU_APPLY);
                    SystemMenuAddHpByPartyId(g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row, 500);
                    SysMenuRemoveItem(id | INV_STACK(1));
                    if ((u16)SysMenuSearchItem(id) != INV_EMPTY) {
                        return;
                    }
                    g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_USE;
                    return;
                } else {
                    PlaySfx(SFX_MENU_BAD);
                }
                break;
            case ITEM_ETHER:
                if (IsCharacterMpFull(g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row) == 0 &&
                    g_ActiveCharacters[g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row].hp != 0) {
                    PlaySfx(SFX_MENU_APPLY);
                    SystemMenuAddMpByPartyId(g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row, 100);
                    SysMenuRemoveItem(id | INV_STACK(1));
                    if ((u16)SysMenuSearchItem(id) != INV_EMPTY) {
                        return;
                    }
                    g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_USE;
                    return;
                } else {
                    PlaySfx(SFX_MENU_BAD);
                }
                break;
            case ITEM_TURBO_ETHER:
                if (IsCharacterMpFull(g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row) == 0 &&
                    g_ActiveCharacters[g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row].hp != 0) {
                    PlaySfx(SFX_MENU_APPLY);
                    SystemMenuAddMpByPartyId(g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row, 10000);
                    SysMenuRemoveItem(id | INV_STACK(1));
                    if ((u16)SysMenuSearchItem(id) != INV_EMPTY) {
                        return;
                    }
                    g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_USE;
                    return;
                } else {
                    PlaySfx(SFX_MENU_BAD);
                }
                break;
            case ITEM_PHOENIXDOWN:
                if (g_ActiveCharacters[g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row].hp == 0) {
                    PlaySfx(SFX_MENU_APPLY);
                    SystemMenuAddHpByPartyId(
                        g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row,
                        g_ActiveCharacters[g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row].maxHp / 4);
                    SysMenuRemoveItem(id | INV_STACK(1));
                    if ((u16)SysMenuSearchItem(id) != INV_EMPTY) {
                        return;
                    }
                    g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_USE;
                    return;
                } else {
                    PlaySfx(SFX_MENU_BAD);
                }
                break;
            case ITEM_TENT:
                for (i = 0, ok = 0; i < NUM_PARTY; i++) {
                    if (Savemap.partyID[i] != CHAR_EMPTY && (IsCharacterHpFull(i) == 0 || IsCharacterMpFull(i) == 0)) {
                        ok = 1;
                    }
                }
                if (ok != 0) {
                    for (i = 0; i < NUM_PARTY; i++) {
                        if (g_ActiveCharacters[i].hp != 0 && Savemap.partyID[i] != CHAR_EMPTY) {
                            SystemMenuAddHpByPartyId(i, 10000);
                            SystemMenuAddMpByPartyId(i, 10000);
                        }
                    }
                    PlaySfx(SFX_MENU_APPLY);
                    SysMenuRemoveItem(id | INV_STACK(1));
                    if ((u16)SysMenuSearchItem(id) != INV_EMPTY) {
                        return;
                    }
                    g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_USE;
                    return;
                } else {
                    PlaySfx(SFX_MENU_BAD);
                }
                break;
            case ITEM_XPOTION:
                if (IsCharacterHpFull(g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row) == 0 &&
                    g_ActiveCharacters[g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row].hp != 0) {
                    PlaySfx(SFX_MENU_APPLY);
                    SystemMenuAddHpByPartyId(g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row, 10000);
                    SysMenuRemoveItem(id | INV_STACK(1));
                    if ((u16)SysMenuSearchItem(id) != INV_EMPTY) {
                        return;
                    }
                    g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_USE;
                    return;
                } else {
                    PlaySfx(SFX_MENU_BAD);
                }
                break;
            case ITEM_ELIXIR:
                if ((IsCharacterHpFull(g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row) == 0 ||
                     IsCharacterMpFull(g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row) == 0) &&
                    g_ActiveCharacters[g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row].hp != 0) {
                    PlaySfx(SFX_MENU_APPLY);
                    SystemMenuAddHpByPartyId(g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row, 10000);
                    SystemMenuAddMpByPartyId(g_ItemMenuWidgets[ITEMMENU_SCREEN_ITEM_SELECTED].row, 10000);
                    SysMenuRemoveItem(id | INV_STACK(1));
                    if ((u16)SysMenuSearchItem(id) != INV_EMPTY) {
                        return;
                    }
                    g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_USE;
                    return;
                } else {
                    PlaySfx(SFX_MENU_BAD);
                }
                break;
            case ITEM_MEGALIXIR:
                for (i = 0, ok = 0; i < NUM_PARTY; i++) {
                    if (Savemap.partyID[i] != CHAR_EMPTY && (IsCharacterHpFull(i) == 0 || IsCharacterMpFull(i) == 0)) {
                        ok = 1;
                    }
                }
                if (ok != 0) {
                    for (i = 0; i < NUM_PARTY; i++) {
                        if (g_ActiveCharacters[i].hp != 0 && Savemap.partyID[i] != CHAR_EMPTY) {
                            SystemMenuAddHpByPartyId(i, 10000);
                            SystemMenuAddMpByPartyId(i, 10000);
                        }
                    }
                    PlaySfx(SFX_MENU_APPLY);
                    SysMenuRemoveItem(id | INV_STACK(1));
                    if ((u16)SysMenuSearchItem(id) != INV_EMPTY) {
                        return;
                    }
                    g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_USE;
                    return;
                } else {
                    PlaySfx(SFX_MENU_BAD);
                }
                break;
            }
        } else if (g_Pad0KeysPressed & PAD_CROSS) {
            PlaySfx(SFX_MENU_BACK);
            g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_USE;
        }
        break;
    case ITEMMENU_SCREEN_KEY_ITEMS:
        if (g_Pad0KeysPressed & PAD_CROSS) {
            PlaySfx(SFX_MENU_BACK);
            g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_SELECTOR;
        }
        break;
    case ITEMMENU_SCREEN_ARRANGE_SELECT:
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            PlaySfx(SFX_MENU_CURSOR_MOVE);
            if (g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_SELECT].row == ITEM_ARRANGE_CUSTOMIZE) {
                SysMenuSetCursorMovement(&g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_CUSTOM], 0, 0, ITEM_COLUMNS, 10,
                                         0, 0, ITEM_COLUMNS, ITEM_ROWS, 0, 0, ITEM_COLUMNS == 1 ? 0 : 2, 0, 0);
                g_ItemMenuSwapStep = 0;
                g_ItemMenuSwapColumn = 0;
                g_ItemMenuSwapRow = 0;
                g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_ARRANGE_CUSTOM;
            } else {
                ArrangeItems(g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_SELECT].row);
                g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_SELECTOR;
            }
        } else if (g_Pad0KeysPressed & PAD_CROSS) {
            PlaySfx(SFX_MENU_BACK);
            g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_SELECTOR;
        }
        break;
    case ITEMMENU_SCREEN_ARRANGE_CUSTOM:
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            switch (g_ItemMenuSwapStep) {
            case 0:
                PlaySfx(SFX_MENU_CURSOR_MOVE);
                g_ItemMenuSwapColumn = g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_CUSTOM].column;
                g_ItemMenuSwapRow = CURSOR_ROW(g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_CUSTOM]);
                g_ItemMenuSwapStep++;
                break;
            case 1: {
#ifdef ITEM_ONE_COLUMN
                u16* first;
                u16 item;
                PlaySfx(SFX_MENU_CURSOR_MOVE);
                first = &Savemap.inventory[g_ItemMenuSwapRow];
                item = *first;
                *first = Savemap.inventory[CURSOR_ROW(g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_CUSTOM])];
                g_ItemMenuSwapStep = 0;
                Savemap.inventory[CURSOR_ROW(g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_CUSTOM])] = item;
#else
                u16* first;
                u16 item;
                s8* column;
                s32 cell;
                PlaySfx(SFX_MENU_CURSOR_MOVE);
                first = &Savemap.inventory[g_ItemMenuSwapRow * 2 + g_ItemMenuSwapColumn];
                column = &g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_CUSTOM].column;
                item = *first;
                cell = g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_CUSTOM].row * 2 + *column;
                g_ItemMenuSwapStep = 0;
                *first = Savemap.inventory[g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_CUSTOM].rowOffset * 2 + cell];
                Savemap.inventory[g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_CUSTOM].rowOffset * 2 +
                                  (g_ItemMenuWidgets[ITEMMENU_SCREEN_ARRANGE_CUSTOM].row * 2 + *column)] = item;
#endif
                break;
            }
            }
        } else if (g_Pad0KeysPressed & PAD_CROSS) {
            PlaySfx(SFX_MENU_BACK);
            g_ItemMenuCurrentScreen = ITEMMENU_SCREEN_SELECTOR;
        }
        break;
    }
}

void ITEMMENU_Exit(void) {}

// Yuffie takes the materia with the highest priority. These three functions keep
// the best MAX_STOLEN_MATERIA of those offered in g_MateriaStealLoot.
static void EvictWeakestStolenMateria(s32 newMateria, s32 priority) {
    s32 i;

    for (i = 0; i < MAX_STOLEN_MATERIA; i++) {
        if (g_MateriaPriority[MATERIA_ID(g_MateriaStealLoot[i])] == priority) {
            g_MateriaStealLoot[i] = newMateria;
            return;
        }
    }
}

static s32 GetLowestStealPriority(void) {
    s32 i;
    s32 lowest;

    lowest = 0xFF;
    for (i = 0; i < MAX_STOLEN_MATERIA; i++) {
        s32 priority = g_MateriaPriority[MATERIA_ID(g_MateriaStealLoot[i])];
        if (priority < lowest) {
            lowest = priority;
        }
    }
    return lowest;
}

static void OfferMateriaToSteal(s32* materia) {
    s32 i;
    s32 lowest;

    if (*materia == MATERIA_EMPTY) {
        return;
    }
    for (i = 0; i < MAX_STOLEN_MATERIA; i++) {
        if (g_MateriaStealLoot[i] == MATERIA_EMPTY) {
            g_MateriaStealLoot[i] = *materia;
            return;
        }
    }
    lowest = GetLowestStealPriority();
    if (g_MateriaPriority[MATERIA_ID(*materia)] < lowest) {
        return;
    }
    EvictWeakestStolenMateria(*materia, lowest);
}

// Puts a returned materia into the first free weapon or armor slot of the
// characters. Returns 0 if placed, 1 if no slot was free.
static s32 ReequipReturnedMateria(s32 materia) {
    s32 charId;
    s32 i;
    s32 j;

    for (charId = NUM_CHARACTERS - 1; charId != -1; charId--) {
        if ((Savemap.phs_visibility_mask >> charId) & 1) {
            for (i = 0; i < NUM_MATERIA_ROW; i++) {
                if (Savemap.party[charId].materia_weapon[i] == MATERIA_EMPTY &&
                    g_WeaponTable[Savemap.party[charId].weapon].materiaSlot[i] != SLOT_NONE) {
                    Savemap.party[charId].materia_weapon[i] = materia;
                    return 0;
                }
            }
            for (j = 0; j < NUM_MATERIA_ROW; j++) {
                if (Savemap.party[charId].materia_armor[j] == MATERIA_EMPTY &&
                    g_ArmorTable[Savemap.party[charId].armor].materiaSlot[j] != SLOT_NONE) {
                    Savemap.party[charId].materia_armor[j] = materia;
                    return 0;
                }
            }
        }
    }
    return 1;
}

static void RemoveMateriaFromPlayer(s32 materia) {
    s32 charId;
    s32 i;

    for (charId = 0; charId < NUM_CHARACTERS; charId++) {
        if ((Savemap.phs_visibility_mask >> charId) & 1) {
            for (i = 0; i < NUM_MATERIA_ROW; i++) {
                if (Savemap.party[charId].materia_weapon[i] == materia) {
                    Savemap.party[charId].materia_weapon[i] = MATERIA_EMPTY;
                    return;
                }
            }
            for (i = 0; i < NUM_MATERIA_ROW; i++) {
                if (Savemap.party[charId].materia_armor[i] == materia) {
                    Savemap.party[charId].materia_armor[i] = MATERIA_EMPTY;
                    return;
                }
            }
        }
    }
    for (i = 0; i < MAX_MATERIA_COUNT; i++) {
        if (Savemap.materia[i] == materia) {
            Savemap.materia[i] = MATERIA_EMPTY;
            return;
        }
    }
}

static void FinalizeMateriaSteal(void) {
    s32 i;

    for (i = 0; i < MAX_STOLEN_MATERIA; i++) {
        if (g_MateriaStealLoot[i] != MATERIA_EMPTY) {
            RemoveMateriaFromPlayer(g_MateriaStealLoot[i]);
        }
    }
    for (i = 0; i < MAX_STOLEN_MATERIA; i++) {
        Savemap.yuffie_stolen_materia[i] = g_MateriaStealLoot[i];
    }
}

void ITEMMENU_StealAllMateria(void) {
    s32 n;
    s32 charId;
    s32 i;
    s32 j;

    for (n = 0; n < MAX_STOLEN_MATERIA; n++) {
        g_MateriaStealLoot[n] = MATERIA_EMPTY;
    }
    for (charId = 0; charId < NUM_CHARACTERS; charId++) {
        if ((Savemap.phs_visibility_mask >> charId) & 1) {
            for (i = 0; i < NUM_MATERIA_ROW; i++) {
                OfferMateriaToSteal(&Savemap.party[charId].materia_weapon[i]);
            }
            for (j = 0; j < NUM_MATERIA_ROW; j++) {
                OfferMateriaToSteal(&Savemap.party[charId].materia_armor[j]);
            }
        }
    }
    for (i = 0; i < MAX_MATERIA_COUNT; i++) {
        OfferMateriaToSteal(&Savemap.materia[i]);
    }
    FinalizeMateriaSteal();
}

// Gives back what Yuffie stole: into free slots of the equipment, the rest into
// the materia inventory.
void ITEMMENU_ReturnStolenMateria(void) {
    s32 i;

    for (i = 0; i < MAX_STOLEN_MATERIA; i++) {
        if (Savemap.yuffie_stolen_materia[i] != MATERIA_EMPTY) {
            if (ReequipReturnedMateria(Savemap.yuffie_stolen_materia[i]) != 0) {
                SysMenuAddMateria(Savemap.yuffie_stolen_materia[i]);
            }
        }
    }
}

// Moves the materia and the accessory of a character into the inventories.
void ITEMMENU_UnequipCharacterMateria(s32 charId) {
    s32 i;

    for (i = 0; i < NUM_MATERIA_ROW; i++) {
        if (Savemap.party[charId].materia_weapon[i] != MATERIA_EMPTY) {
            SysMenuAddMateria(Savemap.party[charId].materia_weapon[i]);
            Savemap.party[charId].materia_weapon[i] = MATERIA_EMPTY;
        }
    }
    for (i = 0; i < NUM_MATERIA_ROW; i++) {
        if (Savemap.party[charId].materia_armor[i] != MATERIA_EMPTY) {
            SysMenuAddMateria(Savemap.party[charId].materia_armor[i]);
            Savemap.party[charId].materia_armor[i] = MATERIA_EMPTY;
        }
    }
    if (Savemap.party[charId].accessory != ACCESSORY_NONE) {
        SysMenuAddItem((Savemap.party[charId].accessory + INV_TYPE_ACCESSORY_START) | INV_STACK(1));
        Savemap.party[charId].accessory = ACCESSORY_NONE;
    }
}

// Puts away the party, the equipment of a character and the first three materia
// of the inventory. The place of the stolen materia is used for that.
void ITEMMENU_BackupCharacterMateria(s32 charId) {
    CharacterBackup* backup = (CharacterBackup*)Savemap.yuffie_stolen_materia;
    s32 i;

    for (i = 0; i < NUM_PARTY; i++) {
        backup->partyID[i] = Savemap.partyID[i];
    }
    backup->weapon = Savemap.party[charId].weapon;
    backup->armor = Savemap.party[charId].armor;
    for (i = 0; i < NUM_BACKUP_MATERIA; i++) {
        backup->materia[i] = Savemap.materia[i];
        Savemap.materia[i] = MATERIA_EMPTY;
    }
    for (i = 0; i < NUM_MATERIA_ROW; i++) {
        backup->weaponMateria[i] = Savemap.party[charId].materia_weapon[i];
        Savemap.party[charId].materia_weapon[i] = MATERIA_EMPTY;
        backup->armorMateria[i] = Savemap.party[charId].materia_armor[i];
        Savemap.party[charId].materia_armor[i] = MATERIA_EMPTY;
    }
    Savemap.party[charId].weapon = 0;
}

void ITEMMENU_RestoreCharacterMateria(s32 charId) {
    CharacterBackup* backup = (CharacterBackup*)Savemap.yuffie_stolen_materia;
    s32 i;

    for (i = 0; i < NUM_PARTY; i++) {
        Savemap.partyID[i] = backup->partyID[i];
    }
    Savemap.party[charId].weapon = backup->weapon;
    Savemap.party[charId].armor = backup->armor;
    for (i = 0; i < NUM_BACKUP_MATERIA; i++) {
        Savemap.materia[i] = backup->materia[i];
    }
    for (i = 0; i < NUM_MATERIA_ROW; i++) {
        Savemap.party[charId].materia_weapon[i] = backup->weaponMateria[i];
        Savemap.party[charId].materia_armor[i] = backup->armorMateria[i];
    }
}

// Loads the coin pattern (64x32, 4bpp) and its CLUT. It stays in VRAM and
// scrolls behind the amount prompt of the battle command that throws coins.
void ITEMMENU_LoadCoinTexture(void) { MENU_LoadTim((u_long*)g_CoinTextureTim, 1008, 288, 272, 480); }
