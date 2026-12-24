#ifndef MENU_H
#define MENU_H

#include <game.h>
#include <savevars.h>
#include "main/sysmenu.h"

// Colours of the menu fonts (rows of the font CLUT).
typedef enum {
    TEXT_GREY = 0,
    TEXT_BLUE = 1,
    TEXT_RED = 2,
    TEXT_GREEN = 4,
    TEXT_CYAN = 5,
    TEXT_YELLOW = 6,
    TEXT_WHITE = 7,
} MenuTextColor;

// Text banks of KERNEL.BIN, the first argument of SysKernGetString. The third
// one picks the name of an entry or its description.
typedef enum {
    KERNEL_TEXT_MAGIC = 0,
    KERNEL_TEXT_SUMMON = 1,
    KERNEL_TEXT_ENEMY_SKILL = 2,
    KERNEL_TEXT_LIMIT = 3,
    KERNEL_TEXT_ITEM = 4,
    KERNEL_TEXT_COMMAND = 5,
    KERNEL_TEXT_MENU = 8,
    KERNEL_TEXT_MATERIA = 13,
    KERNEL_TEXT_KEY_ITEM = 14,
} KernelTextBank;

#define KERNEL_DESCRIPTION 0
#define KERNEL_NAME 8

// Entries of KERNEL_TEXT_MENU.
#define MENU_TEXT_LIMIT 9
#define MENU_TEXT_ENTER_NAME 10
#define MENU_TEXT_ELEMENTS 11
#define MENU_TEXT_SLOTS 0x28
#define MENU_TEXT_GROWTH 0x29
#define MENU_TEXT_NEXT_LEVEL 0x2C
#define MENU_TEXT_ALL 0x2D

// SysMenuSetMenuListAnimation states and menu files.
#define MENU_LIST_CLOSED 0
#define MENU_LIST_SWITCH 4
#define MENU_LIST_CLOSE 5
#define LIMIT_GAUGE_FULL 0xFF
#define MENU_FILE_MAIN 0

typedef struct {
    u8 r;
    u8 g;
    u8 b;
} LimitGaugeColor;

enum {
    LIMIT_COLOR_SADNESS = 0,
    LIMIT_COLOR_FURY = 2,
};
#define MENU_FILE_MATERIA 3
#define MENU_FILE_EQUIP 4
#define MENU_TPAGE(abr) (0x1F | ((abr) << 5))
#define MENU_LOCK_SAVE 0x200

typedef enum {
    MENU_FADE_DONE = -1,
    MENU_FADE_IN = 0,
    MENU_FADE_ACTIVE = 1,
    MENU_FADE_OUT = 2,
} MenuFadeState;

#define PARTY_PORTRAIT_V(slot) ((slot) * 48 + 56)
#define PARTY_PORTRAIT_CLUT(slot) ((slot) + 13)
#define AVATAR_BACKUP_WORDS 2880
#define FONT_BACKUP_WORDS 2560
#define CLUT_BACKUP_WORDS 384

#define INV_ID(item) ((item) & 0x1FF)
#define INV_COUNT(item) ((item) >> 9)
#define INV_STACK(count) ((count) << 9)
#define INV_EMPTY 0xFFFF
#define MATERIA_EMPTY (-1)
#define MATERIA_ID(materia) ((materia) & 0xFF)
#define MATERIA_AP(materia) ((u32)(materia) >> 8)
#define MATERIA_AP_MASTER 0xFFFFFF
#define MATERIA_NONE 0xFF
#define MAGIC_NONE 0xFF

// First weapon that is not the character's any more.
typedef enum {
    WEAPON_INDEX_CLOUD_MAX = 0x10,
    WEAPON_INDEX_BARRET_MAX = 0x20,
    WEAPON_INDEX_TIFA_MAX = 0x30,
    WEAPON_INDEX_AERIS_MAX = 0x3E,
    WEAPON_INDEX_RED_XIII_MAX = 0x49,
    WEAPON_INDEX_YUFFIE_MAX = 0x57,
    WEAPON_INDEX_CAIT_SITH_MAX = 0x65,
    WEAPON_INDEX_VINCENT_MAX = 0x72
} WeaponIndex;

// Icons of the item types, two in a row of the menu texture.
typedef enum {
    ITEM_ICON_ITEM = 0,
    ITEM_ICON_SWORD = 1,
    ITEM_ICON_GLOVE = 2,
    ITEM_ICON_GUN_ARM = 3,
    ITEM_ICON_CLIP = 4,
    ITEM_ICON_STAFF = 5,
    ITEM_ICON_MEGAPHONE = 6,
    ITEM_ICON_GUN = 7,
    ITEM_ICON_SPEAR = 8,
    ITEM_ICON_SHURIKEN = 9,
    ITEM_ICON_ARMOR = 0xA,
    ITEM_ICON_ACCESSORY = 0xB
} ItemIcon;

#define ITEM_ICON_BASE_U 96
#define ITEM_ICON_BASE_V 112
#define ITEM_ICON_SIZE 16
#define ITEM_ICON_CLUT 1

// Entry of the whole list the cursor is on.
#define CURSOR_ROW(table) ((table).row + (table).rowOffset)
#define CURSOR_CELL(table) (CURSOR_ROW(table) * 2 + (table).column) // in a list of two columns

// Letters of the 8x8 font.
#define FONT_PLUS 0xB3
#define FONT_PERCENT 0xD3
#define FONT_TIMES 0xD5
#define FONT_ARROW 0xDA
#define FONT_MINUS 0xE1

// Materia that have a description of their own on the materia screens.
enum {
    MATERIA_MP_PLUS = 0x00,
    MATERIA_HP_PLUS = 0x01,
    MATERIA_SPEED_PLUS = 0x02,
    MATERIA_MAGIC_PLUS = 0x03,
    MATERIA_LUCK_PLUS = 0x04,
    MATERIA_COVER = 0x10,
    MATERIA_ENEMY_SKILL = 0x2C,
    MATERIA_MASTER_COMMAND = 0x30,
    MATERIA_MASTER_MAGIC = 0x49,
    MATERIA_MASTER_SUMMON = 0x5A,
};

// g_MateriaInfoType: what the abilities of the parsed materia are.
enum {
    MATERIA_ABILITY_MAGIC = 1,
    MATERIA_ABILITY_SUMMON = 2,
    MATERIA_ABILITY_COMMAND = 3,
    MATERIA_ABILITY_COMMAND2 = 0x13,
};

// Rows of the text table the materia and the shop menu have in common.
typedef enum {
    MATERIA_TEXT_WEAPON = 0,
    MATERIA_TEXT_ARMOR = 1,
    MATERIA_TEXT_ABILITIES = 2,
    MATERIA_TEXT_EQUIP_EFFECTS = 3,
    MATERIA_TEXT_CHECK = 4,
    MATERIA_TEXT_ARRANGE = 5,
    MATERIA_TEXT_AP = 7,
    MATERIA_TEXT_NEXT_LEVEL = 8,
    MATERIA_TEXT_MASTER = 9,
    MATERIA_TEXT_ARRANGE_MENU = 10, // three lines
    MATERIA_TEXT_SPEED_UP = 15,
    MATERIA_TEXT_COVER_UP = 16,
    MATERIA_TEXT_MAGIC_UP = 17,
    MATERIA_TEXT_LUCK_UP = 18,
    MATERIA_TEXT_STATS = 20,   // the names of MateriaInfo.statBonus
    MATERIA_TEXT_EFFECTS = 25, // by materia id, 5 to 15
    MATERIA_TEXT_MAX_HP_UP = 28,
    MATERIA_TEXT_MAX_MP_UP = 29,
} MateriaText;

// Materia slot types of WeaponRecord and ArmorRecord. A linked pair is a left
// slot followed by a right one.
typedef enum {
    SLOT_NONE = 0,
    SLOT_LINK_RIGHT = 3,
    SLOT_GROWTH = 5, // this and above: slots that let materia grow
    SLOT_GROWTH_LINK_RIGHT = 7,
} MateriaSlotType;

// Rows of g_EquipText and g_ShopEquipText. The first ones are the names of the EquipKind.
typedef enum {
    EQUIP_TEXT_STATS = 10,
    EQUIP_TEXT_GROWTH = 19,
} EquipText;

extern s32 g_EquipMenuOpen;
extern s32 g_MenuPartySlot; // party slot chosen in the main menu
extern s32 g_PartyLimitsPending;
extern s16 g_MateriaMenuUnlocked;
extern u8 g_MateriaInfoMode;
extern u8 g_MateriaMenuVisible;
extern u16 g_MenuLocationFlags;

// The drawing functions keep only the low 16 bits of a coordinate and the low 8 of a
// texture offset or colour; the menus hand them plain ints.
void SysMenuNop(void);
void SysMenuDrawCharStatus(s32 x, s32 y, s32 charId);     // name, level, HP and MP of a character
void SysMenuDrawPartyStatus(s32 x, s32 y, s32 partySlot); // the same of a party member
const char* SysGetMateriaName(s32 materiaId);             // materia name
const char* SysGetItemName(s32 itemId);                   // item name
void SysResetObtainedMateria(void);
void SystemMenuRemoveMpByPartyId(s32 partySlot, s32 amount); // take MP from a party member
u8* GetPartySlotWeaponMateriaSlots(s32 partySlot);
void MENU_OutlineRect(s32 x, s32 y, s32 w, s32 h, s32 brightness);
void SysMenuAddItem(s32 item);
void SysMenuClose(void);
void SysMenuDraw8widthFont(s32 x, s32 y, const char* str, s32 color);
void SysMenuDrawDigitsWithLeadingZeroes(s32 x, s32 y, u32 value, s32 digits, s32 color);
void SysMenuDrawMenuList(s32 buffer);
void SysMenuDrawProgressBar(s32 x, s32 y, s32 w, s32 h, s32 r, s32 g, s32 b);
void SysMenuDrawSingleFontLetter(s32 x, s32 y, s32 letter, s32 color);
void SysMenuDrawTexturedRect(s16 x, s16 y, s32 u, s32 v, s32 w, s32 h, s16 clut, s32 semiTrans);
s32 SysMenuGetInventoryRestrictionMask(s32 itemId); // ItemRestrictionFlags
void SysMenuLoadAvatars(void);
void SysMenuLoadMenuFileById(s32 menuId);
void SysMenuRemoveItem(s32 item);
void SysMenuRequestAddWindow(const char* text, s32 color);
s32 SysMenuSearchItem(s32 itemId);
void SysParseMateriaEquip(u32 materia);
void SystemMenuAddPartyGold(u32 amount);
u32 SystemMenuRemovePartyGold(u32 amount);

#endif
