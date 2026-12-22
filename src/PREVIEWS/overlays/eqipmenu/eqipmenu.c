//! PSYQ=3.3 CC1=2.7.2
#include "menu/menu.h"

#define EQUIPMENT_LOCKED 1 // Savemap.memory_bank_3[0x6F]: the party can't change its equipment
#define MAX_EQUIP_ITEMS 48
#define NUM_GROWTH_TEXTS 4 // the row after them is for an unknown growth
#define MAGIC_NONE 0xFF
#define SPELL_COUNT_INFINITE 0xFF

typedef enum {
    EQUIP_STATE_SLOT, // choosing what to change
    EQUIP_STATE_LIST, // choosing the new item
} EquipState;

typedef enum {
    EQUIP_KIND_WEAPON,
    EQUIP_KIND_ARMOR,
    EQUIP_KIND_ACCESSORY,
} EquipKind;

// States of the materia menu, each with the cursor g_MateriaMenuTables[state].
typedef enum {
    MATERIA_STATE_PANEL = 0,     // "Check" or "Arrange"
    MATERIA_STATE_SLOT = 1,      // the slots of the weapon and the armor
    MATERIA_STATE_INVENTORY = 3, // the materia to put into the slot
    MATERIA_STATE_COMMAND = 4,   // "Check": the commands of the character
    MATERIA_STATE_MAGIC = 5,     // and the spells behind them
    MATERIA_STATE_SUMMON = 6,
    MATERIA_STATE_ENEMY_SKILL = 7,
    MATERIA_STATE_ARRANGE = 8, // sort, remove all or throw away
    MATERIA_STATE_DISCARD = 9, // the materia to throw away
    MATERIA_STATE_DISCARD_CONFIRM = 10,
} MateriaState;

typedef enum {
    MATERIA_SLOTS_WEAPON,
    MATERIA_SLOTS_ARMOR,
} MateriaSlotsRow;

typedef enum {
    SPELL_MAGIC,
    SPELL_SUMMON,
    SPELL_ENEMY_SKILL,
} SpellType;

// ActiveCharCommandMenu.initialCursorAction of the commands with a list.
typedef enum {
    COMMAND_ACTION_MAGIC = 1,
    COMMAND_ACTION_SUMMON = 2,
    COMMAND_ACTION_ENEMY_SKILL = 4,
    COMMAND_ACTION_W_MAGIC = 8,
    COMMAND_ACTION_W_SUMMON = 9,
} CommandAction;

typedef struct {
    SVECTOR normals[3];
    SVECTOR vertices[3];
} MateriaModelFace;

typedef struct {
    s32 count;
    MateriaModelFace faces[1];
    POLY_FT3 polys[2][1]; // for both frame buffers
} MateriaModel;

typedef s32 (*SortCmp)(s32 a, s32 b, s32** items);
typedef void (*SortSwap)(s32 a, s32 b, s32** items);

void MATERIA_Exit(void);
static void MateriaIdle(void);
static void MateriaModelInit();

u8 g_EquipText[24][14] = {
    _S("ぶ　き："),
    _S("ぼうぐ："),
    _S("アクセサリ："),
    _S("アクセサリ："),
    _S("ちから"),
    _S("すばやさ"),
    _S("たいりょく"),
    _S("せいしん"),
    _S("まりょく"),
    _S("うん"),
    _S("こうげきりょく"),
    _S("めいちゅうりつ"),
    _S("ぼうぎょりょく"),
    _S("かいひりつ"),
    _S("まほうこうげき"),
    _S("まほうぼうぎょ"),
    _S("まほうかいひりつ"),
    _S("マテリアあな"),
    _S("マテリアせいちょう"),
    _S("なし"),
    _S("つうじょう"),
    _S("２ばい"),
    _S("３ばい"),
    _S("うんこ"),
};
s32 g_EquipColor[3] = {0, 0, 0xFF00};
MenuRect g_EquipWindows[5] = {
    {0, 5, 364, 56},
    {0, 61, 364, 24},
    {0, 81, 230, 52},
    {0, 125, 230, 96},
    {226, 81, 138, 140},
};
// question, yes, no
u8 g_MateriaDiscardText[3][16] = {
    _S("ほんとうに、すてていいですか？"),
    _S("はい"),
    _S("いいえ"),
};
u8 g_MateriaLockedText[16] = _S("セフィロス「・・・・・・」");
u8 g_MateriaText[42][16] = {
    _S("ぶ　き："),
    _S("ぼうぐ："),
    _S("アビリティリスト"),
    _S("そうびこうか"),
    _S("チェック"),
    _S("せいとん"),
    _S("おぼえたかず　　　／２４"),
    _S("ＡＰ"),
    _S("つぎのレベルまであと"),
    _S("ＭＡＳＴＥＲ"),
    _S("せいとん"),
    _S("すべてはずす"),
    _S("すてる"),
    _S(""),
    _S(""),
    _S("すばやさ　　　％ＵＰ"),
    _S("かばう　　　％ＵＰ"),
    _S("まりょく　　　％ＵＰ"),
    _S("うん　　　％ＵＰ"),
    _S("ＭＡＳＴＥＲ"),
    _S("ちから"),
    _S("たいりょく"),
    _S("まりょく"),
    _S("まほうぼうぎょ"),
    _S("すばやさ"),
    _S("うん"),
    _S("ＭＡＸＨＰ"),
    _S("ＭＡＸＭＰ"),
    _S("ＭＡＸＨＰ　　　％ＵＰ"),
    _S("ＭＡＸＭＰ　　　％ＵＰ"),
    _S("けいけんちＵＰ"),
    _S("ギルＵＰ"),
    _S("エンカウントりつＤＯＷＮ"),
    _S("エンカウントりつＵＰ"),
    _S("チョコボにあえる"),
    _S("せんせいりつＵＰ"),
    _S("えんきょりこうげき"),
    _S("ぜんたいこうげき"),
    _S("たたかうカウンター"),
    _S("ぜんたいこうげき"),
    _S("れんぞくこうげき"),
    _S("ＨＰＭＰチェンジ"),
};
s32 g_MateriaState = -1;
// commands, spells, MP cost
MenuRect g_MateriaCommandWindows[3] = {
    {28, 100, 0, 56},
    {28, 160, 251, 56},
    {0, 0, 69, 56},
};
// by the number of command columns
s16 g_MateriaCommandWidths[14] = {
    60, 104, 152, 192, 0, 0, 0, 0, 0, 0, 0, 0, 0, 255,
};
MenuRect g_MateriaWindows[8] = {
    {0, 5, 364, 68},
    {0, 73, 364, 24},
    {0, 93, 222, 128},
    {218, 93, 146, 128},
    {0, 93, 364, 128},
    {148, 22, 64, 44},
    {88, 17, 172, 51},
    {0, 0, 0, 0},
};
u16 g_MateriaModelAngle[6] = {0, 0, 0, 0, 0, 0};
s32 g_MateriaModelZ[3] = {1024, 0, 4096};
u8 g_EquipItemList[424];        // what the character can wear, from 0 for each kind
MenuTable g_EquipMenuTables[4]; // by EquipState
s32 g_EquipPartySlot;
s32 g_EquipState;
s32 g_EquipChanged;
MenuScrollbar g_EquipScrollbar;
s32 g_EquipItemCount;
MateriaInfo* g_MateriaMenuInfo;
s32 g_MateriaCharId;
u8 g_MateriaPolyBuffer[2][0x3500];
u8 g_MateriaInfoBuffer[128];
MenuTable g_MateriaMenuTables[16];
s32 g_MateriaPartySlot;
u8 g_MateriaWork[4];
s32 g_MateriaSelectedId;
s32 g_MateriaFrame;
SavePartyMember* g_MateriaParty;
ActiveCharCommandMenu* g_MateriaCommands;
MenuScrollbar g_MateriaScrollbar;
u8 g_MateriaBuffer[32916];

static void EquipPlaySfx(u16 id) {
    g_AkaoCmd.opcode = AKAO_PLAY_MENU_SOUND;
    g_AkaoCmd.params[0] = id;
    g_AkaoCmd.params[1] = id;
    AkaoExec();
}

static void EquipStub(void) { SysMenuNop(); }

// Draws the empty materia slots of a weapon or armor.
static void EquipDrawMateriaSlots(s32 x, s32 y, u8* slots) {
    RECT rect;
    s32 i;

    for (i = 0; i < NUM_MATERIA_ROW; i++) {
        if (slots[i] != SLOT_NONE && (slots[i] == SLOT_LINK_RIGHT || slots[i] == SLOT_GROWTH_LINK_RIGHT)) {
            SysMenuDrawTexturedRect(x + i * 16 - 8, y, 112, 48, 16, 16, 1, 0);
        }
    }
    for (i = 0; i < NUM_MATERIA_ROW; i++) {
        if (slots[i] != SLOT_NONE) {
            if (slots[i] >= SLOT_GROWTH) {
                SysMenuDrawTexturedRect(x + i * 16, y, 128, 48, 16, 16, 1, 0);
            } else {
                SysMenuDrawTexturedRect(x + i * 16, y, 112, 32, 16, 16, 1, 0);
            }
        }
    }
    setRECT(&rect, x - 2, y, 128, 11);
    SysMenuDrawScrollbarTrack(&rect);
    SysMenuSetDrawMode(0, 1, 0x1F, NULL);
}

// Lists what the character can wear of one kind.
static void EquipBuildItemList(s32 kind) {
    s32 i;
    s32 n;
    s32 id;
    u16 item;

    switch (kind) {
    case EQUIP_KIND_WEAPON:
        for (i = 0, n = 0; i < MAX_INVENTORY_COUNT; i++) {
            item = Savemap.inventory[i];
            if (item != INV_EMPTY) {
                id = INV_ID(item);
                if (id >= INV_TYPE_WEAPON_START && id < INV_TYPE_WEAPON_END) {
                    id -= INV_TYPE_WEAPON_START;
                    if ((g_WeaponTable[id].equipMask >> Savemap.partyID[g_EquipPartySlot]) & 1) {
                        g_EquipItemList[n++] = id;
                    }
                }
            }
        }
        break;
    case EQUIP_KIND_ARMOR:
        for (i = 0, n = 0; i < MAX_INVENTORY_COUNT; i++) {
            item = Savemap.inventory[i];
            if (item != INV_EMPTY) {
                id = INV_ID(item);
                if (id >= INV_TYPE_ARMOR_START && id < INV_TYPE_ARMOR_END) {
                    id -= INV_TYPE_ARMOR_START;
                    if ((g_ArmorTable[id].equipMask >> Savemap.partyID[g_EquipPartySlot]) & 1) {
                        g_EquipItemList[n++] = id;
                    }
                }
            }
        }
        break;
    case EQUIP_KIND_ACCESSORY:
        for (i = 0, n = 0; i < MAX_INVENTORY_COUNT; i++) {
            item = Savemap.inventory[i];
            if (item != INV_EMPTY) {
                id = INV_ID(item);
                if (id >= INV_TYPE_ACCESSORY_START && id < INV_TYPE_ACCESSORY_START + 64) {
                    id -= INV_TYPE_ACCESSORY_START;
                    if ((g_AccessoryTable[id].equipMask >> Savemap.partyID[g_EquipPartySlot]) & 1) {
                        g_EquipItemList[n++] = id;
                    }
                }
            }
        }
        break;
    }
    g_EquipItemCount = n;
    for (; n < MAX_EQUIP_ITEMS; n++) {
        g_EquipItemList[n] = 0xFF;
    }
}

void EQIPMENU_Init(void) {
    g_EquipState = EQUIP_STATE_SLOT;
    g_EquipChanged = 0;
    g_EquipPartySlot = g_MenuPartySlot;
    SysMenuSetCursorMovement(&g_EquipMenuTables[EQUIP_STATE_SLOT], 0, 0, 1, 3, 0, 0, 1, 3, 0, 0, 0, 1, 0);
    SysMenuSetCursorMovement(&g_EquipMenuTables[EQUIP_STATE_LIST], 0, 0, 1, 8, 0, 0, 1, 16, 0, 0, 0, 0, 0);
}

static void EquipDummy(void) {}

static inline s32 EquipStatColor(s32 current, s32 next) {
    if (current < next) {
        return TEXT_YELLOW;
    }
    if (next < current) {
        return TEXT_RED;
    }
    return TEXT_WHITE;
}

// Draws the stats that depend on the equipment and, while an item is being
// chosen, what they would become.
static void EquipDrawStats(s32 x, s32 y) {
    s32 i;
    s32 id;
    s32 oldAttack, oldHit, oldDefense, oldEvade, oldMagicAttack, oldMagicDefense, oldMagicEvade;
    s32 attack, hit, defense, evade, magicAttack, magicDefense, magicEvade;
    s32 n;

    id = Savemap.partyID[g_EquipPartySlot];
    for (i = 0; i < 7; i++) {
        SysMenuDraw8widthFont(x, y + i * 12, g_EquipText[EQUIP_TEXT_STATS + i], TEXT_CYAN);
        SysMenuDrawSingleFontLetter(x + 116, y + i * 12, FONT_ARROW, TEXT_CYAN);
    }
    attack = g_WeaponTable[Savemap.party[g_BattleCharIdToCharId[id]].weapon].attack;
    oldAttack = attack;
    hit = g_WeaponTable[Savemap.party[g_BattleCharIdToCharId[id]].weapon].attackPercent;
    oldHit = hit;
    defense = g_ArmorTable[Savemap.party[g_BattleCharIdToCharId[id]].armor].defense;
    oldDefense = defense;
    evade = g_ArmorTable[Savemap.party[g_BattleCharIdToCharId[id]].armor].defensePercent;
    oldEvade = evade;
    magicDefense = g_ArmorTable[Savemap.party[g_BattleCharIdToCharId[id]].armor].magicDefense;
    oldMagicDefense = magicDefense;
    magicEvade = g_ArmorTable[Savemap.party[g_BattleCharIdToCharId[id]].armor].magicDefensePercent;
    oldMagicEvade = magicEvade;
    magicAttack = 0;
    oldMagicAttack = magicAttack;
    SysMenuDrawDigitsWithoutLeadingZeroes(x + 88, y, attack, 3, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + 88, y + 12, hit, 3, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + 88, y + 24, defense, 3, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + 88, y + 36, evade, 3, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + 88, y + 48, magicAttack, 3, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + 88, y + 60, magicDefense, 3, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + 88, y + 72, magicEvade, 3, TEXT_WHITE);
    if (g_EquipState != EQUIP_STATE_SLOT) {
        if (g_EquipMenuTables[EQUIP_STATE_SLOT].row != EQUIP_KIND_ACCESSORY) {
            switch (g_EquipMenuTables[EQUIP_STATE_SLOT].row) {
            case EQUIP_KIND_WEAPON:
                n = g_EquipItemList[CURSOR_ROW(g_EquipMenuTables[EQUIP_STATE_LIST])];
                attack = g_WeaponTable[n].attack;
                hit = g_WeaponTable[n].attackPercent;
                break;
            case EQUIP_KIND_ARMOR:
                n = g_EquipItemList[CURSOR_ROW(g_EquipMenuTables[EQUIP_STATE_LIST])];
                defense = g_ArmorTable[n].defense;
                evade = g_ArmorTable[n].defensePercent;
                magicDefense = g_ArmorTable[n].magicDefense;
                magicEvade = g_ArmorTable[n].magicDefensePercent;
                break;
            }
        }
        SysMenuDrawDigitsWithoutLeadingZeroes(x + 130, y, attack, 3, EquipStatColor(oldAttack, attack));
        SysMenuDrawDigitsWithoutLeadingZeroes(x + 130, y + 12, hit, 3, EquipStatColor(oldHit, hit));
        SysMenuDrawDigitsWithoutLeadingZeroes(x + 130, y + 24, defense, 3, EquipStatColor(oldDefense, defense));
        SysMenuDrawDigitsWithoutLeadingZeroes(x + 130, y + 36, evade, 3, EquipStatColor(oldEvade, evade));
        SysMenuDrawDigitsWithoutLeadingZeroes(x + 130, y + 48, magicAttack, 3,
                                              EquipStatColor(oldMagicAttack, magicAttack));
        SysMenuDrawDigitsWithoutLeadingZeroes(x + 130, y + 60, magicDefense, 3,
                                              EquipStatColor(oldMagicDefense, magicDefense));
        SysMenuDrawDigitsWithoutLeadingZeroes(x + 130, y + 72, magicEvade, 3,
                                              EquipStatColor(oldMagicEvade, magicEvade));
    }
}

s32 EQIPMENU_Update(s32 frame) {
    RECT unused;
    RECT rect;
    SavePartyMember* chars;
    s32 i;
    s32 n;
    s32 item;
    s32 old;
    s32 x, y;
    const char* name;
    s32 id;
    u8* slots;
    s32 growth;

    SysMenuDrawMenuList(g_MenuRenderBufferIndex);
    id = g_BattleCharIdToCharId[Savemap.partyID[g_EquipPartySlot]];
    chars = Savemap.party;
    if (g_EquipState == EQUIP_STATE_LIST) {
        if (g_EquipItemCount >= 9) {
            g_EquipScrollbar.visibleRows = 8;
            g_EquipScrollbar.totalRows = g_EquipItemCount;
            g_EquipScrollbar.topRow = g_EquipMenuTables[EQUIP_STATE_LIST].rowOffset;
            g_EquipScrollbar.track.x = 352;
            g_EquipScrollbar.track.y = 85;
            g_EquipScrollbar.track.w = 10;
            g_EquipScrollbar.track.h = 133;
            SysMenuDrawScrollbar(&g_EquipScrollbar);
        }
        SysMenuDebugMark(9);
        n = 8;
        if (g_EquipItemCount < 9) {
            n = g_EquipItemCount;
        }
        if (g_EquipMenuTables[EQUIP_STATE_LIST].scrolling != 0) {
            n++;
        }
        for (i = 0; i < n; i++) {
            switch (g_EquipMenuTables[EQUIP_STATE_SLOT].row) {
            case EQUIP_KIND_WEAPON:
                item = g_EquipItemList[i + g_EquipMenuTables[EQUIP_STATE_LIST].rowOffset] + INV_TYPE_WEAPON_START;
                break;
            case EQUIP_KIND_ARMOR:
                item = g_EquipItemList[i + g_EquipMenuTables[EQUIP_STATE_LIST].rowOffset] + INV_TYPE_ARMOR_START;
                break;
            case EQUIP_KIND_ACCESSORY:
                item = g_EquipItemList[i + g_EquipMenuTables[EQUIP_STATE_LIST].rowOffset] + INV_TYPE_ACCESSORY_START;
                break;
            }
            name = SysGetItemName(item);
            x = i * 16;
            y = g_EquipMenuTables[EQUIP_STATE_LIST].scrollAnimY * 4 + 90;
            SysMenuDrawString(246, x + y, name, TEXT_WHITE);
        }
    }
    setRECT(&rect, 178, 85, 186, 133);
    SysMenuSetDrawenv(&g_MenuDrawEnvs[g_MenuRenderBufferIndex], &rect);
    switch (g_EquipState) {
    case EQUIP_STATE_SLOT:
        SysMenuDrawCursor(124, (g_EquipMenuTables[EQUIP_STATE_SLOT].row * 16 + 13));
        if (g_EquipMenuTables[EQUIP_STATE_SLOT].row != EQUIP_KIND_ACCESSORY) {
            SysMenuDrawString(16, g_EquipWindows[2].y + 10,
                              SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_SLOTS, KERNEL_NAME), TEXT_CYAN);
            SysMenuDrawString(16, g_EquipWindows[2].y + 30,
                              SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_GROWTH, KERNEL_NAME), TEXT_CYAN);
            switch (g_EquipMenuTables[EQUIP_STATE_SLOT].row) {
            case EQUIP_KIND_WEAPON:
                item = Savemap.party[g_BattleCharIdToCharId[Savemap.partyID[g_EquipPartySlot]]].weapon;
                EquipDrawMateriaSlots(92, g_EquipWindows[2].y + 10, g_WeaponTable[item].materiaSlot);
                growth = g_WeaponTable[item].materiaGrowth;
                break;
            case EQUIP_KIND_ARMOR:
                item = Savemap.party[g_BattleCharIdToCharId[Savemap.partyID[g_EquipPartySlot]]].armor;
                EquipDrawMateriaSlots(92, g_EquipWindows[2].y + 10, g_ArmorTable[item].materiaSlot);
                growth = g_ArmorTable[item].materiaGrowth;
                break;
            }
            if (growth >= NUM_GROWTH_TEXTS) {
                growth = NUM_GROWTH_TEXTS;
            } else if (growth < 0) {
                growth = NUM_GROWTH_TEXTS;
            }
            SysMenuDrawString(146 - SysGetSingleStringWidth(g_EquipText[EQUIP_TEXT_GROWTH + growth]) / 2,
                              g_EquipWindows[2].y + 30, g_EquipText[EQUIP_TEXT_GROWTH + growth], TEXT_WHITE);
        }
        break;
    case EQUIP_STATE_LIST:
        if (frame & 2) {
            SysMenuDrawCursor(124, (g_EquipMenuTables[EQUIP_STATE_SLOT].row * 16 + 13));
        }
        SysMenuDrawCursor(221, g_EquipMenuTables[EQUIP_STATE_LIST].row * 16 + 92);
        if (g_EquipMenuTables[EQUIP_STATE_SLOT].row != EQUIP_KIND_ACCESSORY) {
            SysMenuDrawString(16, g_EquipWindows[2].y + 10,
                              SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_SLOTS, KERNEL_NAME), TEXT_CYAN);
            SysMenuDrawString(16, g_EquipWindows[2].y + 30,
                              SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_GROWTH, KERNEL_NAME), TEXT_CYAN);
            switch (g_EquipMenuTables[EQUIP_STATE_SLOT].row) {
            case EQUIP_KIND_WEAPON:
                item = g_EquipItemList[CURSOR_ROW(g_EquipMenuTables[EQUIP_STATE_LIST])];
                EquipDrawMateriaSlots(92, g_EquipWindows[2].y + 10, g_WeaponTable[item].materiaSlot);
                growth = g_WeaponTable[item].materiaGrowth;
                break;
            case EQUIP_KIND_ARMOR:
                item = g_EquipItemList[CURSOR_ROW(g_EquipMenuTables[EQUIP_STATE_LIST])];
                EquipDrawMateriaSlots(92, g_EquipWindows[2].y + 10, g_ArmorTable[item].materiaSlot);
                growth = g_ArmorTable[item].materiaGrowth;
                break;
            }
            if (growth >= NUM_GROWTH_TEXTS) {
                growth = NUM_GROWTH_TEXTS;
            } else if (growth < 0) {
                growth = NUM_GROWTH_TEXTS;
            }
            SysMenuDrawString(146 - SysGetSingleStringWidth(g_EquipText[EQUIP_TEXT_GROWTH + growth]) / 2,
                              g_EquipWindows[2].y + 30, g_EquipText[EQUIP_TEXT_GROWTH + growth], TEXT_WHITE);
        }
        break;
    }
    SysMenuDebugMark(8);
    for (i = 0; i < 3; i++) {
        SysMenuDraw8widthFont(150, i * 16 + 14, g_EquipText[i], TEXT_CYAN);
    }
    EquipDrawStats(32, g_EquipWindows[3].y + 12);
    setRECT(&rect, 0, 0, 256, 256);
    SysMenuSetDrawMode(0, 1, 0x7F, &rect);
    SysMenuDrawPartyStatus(66, 13, g_EquipPartySlot);
    SysMenuDrawAvatar(10, 9, 48, 48, 0, g_EquipPartySlot * 48 + 56, 48, 48, g_EquipPartySlot + 13, 0);
    setRECT(&rect, 0, 0, 256, 256);
    SysMenuSetDrawMode(0, 1, 0x7F, &rect);
    SysMenuDebugMark(10);
    SysMenuDrawString(182, 11, SysGetItemName(chars[id].weapon + INV_TYPE_WEAPON_START), TEXT_WHITE);
    SysMenuDrawString(182, 27, SysGetItemName(chars[id].armor + INV_TYPE_ARMOR_START), TEXT_WHITE);
    if (chars[id].accessory != ACCESSORY_NONE) {
        SysMenuDrawString(198, 43, SysGetItemName(chars[id].accessory + INV_TYPE_ACCESSORY_START), TEXT_WHITE);
    }
    if (g_EquipState == EQUIP_STATE_LIST) {
        switch (g_EquipMenuTables[EQUIP_STATE_SLOT].row) {
        case EQUIP_KIND_WEAPON:
            SysMenuDrawString(24, g_EquipWindows[1].y + 6,
                              SysKernGetString(KERNEL_TEXT_ITEM,
                                               g_EquipItemList[g_EquipMenuTables[EQUIP_STATE_LIST].rowOffset +
                                                               g_EquipMenuTables[EQUIP_STATE_LIST].row] +
                                                   INV_TYPE_WEAPON_START,
                                               KERNEL_DESCRIPTION),
                              TEXT_WHITE);
            break;
        case EQUIP_KIND_ARMOR:
            SysMenuDrawString(24, g_EquipWindows[1].y + 6,
                              SysKernGetString(KERNEL_TEXT_ITEM,
                                               g_EquipItemList[g_EquipMenuTables[EQUIP_STATE_LIST].rowOffset +
                                                               g_EquipMenuTables[EQUIP_STATE_LIST].row] +
                                                   INV_TYPE_ARMOR_START,
                                               KERNEL_DESCRIPTION),
                              TEXT_WHITE);
            break;
        case EQUIP_KIND_ACCESSORY:
            SysMenuDrawString(24, g_EquipWindows[1].y + 6,
                              SysKernGetString(KERNEL_TEXT_ITEM,
                                               g_EquipItemList[g_EquipMenuTables[EQUIP_STATE_LIST].rowOffset +
                                                               g_EquipMenuTables[EQUIP_STATE_LIST].row] +
                                                   INV_TYPE_ACCESSORY_START,
                                               KERNEL_DESCRIPTION),
                              TEXT_WHITE);
            break;
        }
    } else {
        switch (g_EquipMenuTables[EQUIP_STATE_SLOT].row) {
        case EQUIP_KIND_WEAPON:
            SysMenuDrawString(
                24, g_EquipWindows[1].y + 6,
                SysKernGetString(KERNEL_TEXT_ITEM,
                                 Savemap.party[g_BattleCharIdToCharId[Savemap.partyID[g_EquipPartySlot]]].weapon +
                                     INV_TYPE_WEAPON_START,
                                 KERNEL_DESCRIPTION),
                TEXT_WHITE);
            break;
        case EQUIP_KIND_ARMOR:
            SysMenuDrawString(
                24, g_EquipWindows[1].y + 6,
                SysKernGetString(KERNEL_TEXT_ITEM,
                                 Savemap.party[g_BattleCharIdToCharId[Savemap.partyID[g_EquipPartySlot]]].armor +
                                     INV_TYPE_ARMOR_START,
                                 KERNEL_DESCRIPTION),
                TEXT_WHITE);
            break;
        case EQUIP_KIND_ACCESSORY:
            if (Savemap.party[g_BattleCharIdToCharId[Savemap.partyID[g_EquipPartySlot]]].accessory != ACCESSORY_NONE) {
                SysMenuDrawString(
                    24, g_EquipWindows[1].y + 6,
                    SysKernGetString(
                        KERNEL_TEXT_ITEM,
                        Savemap.party[g_BattleCharIdToCharId[Savemap.partyID[g_EquipPartySlot]]].accessory +
                            INV_TYPE_ACCESSORY_START,
                        KERNEL_DESCRIPTION),
                    TEXT_WHITE);
            }
            break;
        }
    }
    for (n = 0; n < 5; n++) {
        SysMenuDrawWindow(&g_EquipWindows[n]);
    }
    if (SysMenuGetMenuListState() == 0) {
        SysMenuHandleButtons(&g_EquipMenuTables[g_EquipState]);
        switch (g_EquipState) {
        case EQUIP_STATE_SLOT:
            if (g_Pad0KeysRepeat & PAD_L1) {
                do {
                    if (--g_EquipPartySlot < 0) {
                        g_EquipPartySlot = 2;
                    }
                } while (Savemap.partyID[g_EquipPartySlot] == CHAR_EMPTY);
            } else if (g_Pad0KeysRepeat & PAD_R1) {
                do {
                    if (++g_EquipPartySlot >= 3) {
                        g_EquipPartySlot = 0;
                    }
                } while (Savemap.partyID[g_EquipPartySlot] == CHAR_EMPTY);
            }
            if (g_Pad0KeysRepeat & PAD_CROSS) {
                if (g_EquipChanged != 0 && (g_MateriaMenuUnlocked != 0 || g_MateriaMenuVisible != 0)) {
                    EquipPlaySfx(SFX_MENU_CURSOR_MOVE);
                    SysMenuSetMenuListAnimation(MENU_LIST_SWITCH, MENU_FILE_MATERIA);
                    SysMenuLoadMenuFileById(MENU_FILE_MATERIA);
                    g_MenuPartySlot = g_EquipPartySlot;
                } else {
                    EquipPlaySfx(SFX_MENU_BACK);
                    SysMenuSetMenuListAnimation(MENU_LIST_CLOSE, 0);
                    SysMenuLoadMenuFileById(MENU_FILE_MAIN);
                }
            } else if (g_Pad0KeysPressed & PAD_CIRCLE) {
                EquipBuildItemList(g_EquipMenuTables[EQUIP_STATE_SLOT].row);
                if (g_EquipItemCount == 0 || (Savemap.memory_bank_3[0x6F] & EQUIPMENT_LOCKED)) {
                    EquipPlaySfx(SFX_MENU_BAD);
                } else {
                    EquipPlaySfx(SFX_MENU_CURSOR_MOVE);
                    g_EquipState = EQUIP_STATE_LIST;
                    n = 8;
                    if (g_EquipItemCount < 9) {
                        n = g_EquipItemCount;
                    }
                    SysMenuSetCursorMovement(&g_EquipMenuTables[EQUIP_STATE_LIST], 0, 0, 1, n, 0, 0, 1,
                                             g_EquipItemCount, 0, 0, 0, 0, 0);
                }
            } else if ((g_Pad0KeysRepeat & PAD_SQUARE) && (g_MateriaMenuUnlocked != 0 || g_MateriaMenuVisible != 0)) {
                EquipPlaySfx(SFX_MENU_CURSOR_MOVE);
                SysMenuSetMenuListAnimation(MENU_LIST_SWITCH, MENU_FILE_MATERIA);
                SysMenuLoadMenuFileById(MENU_FILE_MATERIA);
                g_MenuPartySlot = g_EquipPartySlot;
            } else if ((g_Pad0KeysRepeat & PAD_TRIANGLE) && !(Savemap.memory_bank_3[0x6F] & EQUIPMENT_LOCKED) &&
                       g_EquipMenuTables[EQUIP_STATE_SLOT].row == EQUIP_KIND_ACCESSORY) {
                EquipPlaySfx(SFX_MENU_BACK);
                if (chars[id].accessory != ACCESSORY_NONE) {
                    SysMenuAddItem((chars[id].accessory + INV_TYPE_ACCESSORY_START) | INV_STACK(1));
                }
                chars[id].accessory = ACCESSORY_NONE;
                SysInitPlayerStatFromEquip(g_EquipPartySlot);
                SysInitPlayerStatFromMateria((u8)g_EquipPartySlot);
                SysCalcTotalLureGilPreempVal();
            }
            break;
        case EQUIP_STATE_LIST:
            if (g_Pad0KeysPressed & PAD_CIRCLE) {
                EquipPlaySfx(SFX_1BF);
                g_EquipState = EQUIP_STATE_SLOT;
                item = g_EquipItemList[CURSOR_ROW(g_EquipMenuTables[EQUIP_STATE_LIST])];
                switch (g_EquipMenuTables[EQUIP_STATE_SLOT].row) {
                case EQUIP_KIND_WEAPON:
                    old = chars[id].weapon;
                    chars[id].weapon = item;
                    slots = g_WeaponTable[item].materiaSlot;
                    g_EquipChanged = 1;
                    old += INV_TYPE_WEAPON_START;
                    item += INV_TYPE_WEAPON_START;
                    for (n = 0; n < 8; n++) {
                        if (slots[n] == 0 && chars[id].materia_weapon[n] != MATERIA_EMPTY) {
                            SysResetObtainedMateria();
                            SysAddMateriaReplacingLowest(chars[id].materia_weapon[n]);
                            SysResetObtainedMateria();
                            chars[id].materia_weapon[n] = MATERIA_EMPTY;
                        }
                    }
                    SysMenuAddItem(old | INV_STACK(1));
                    break;
                case EQUIP_KIND_ARMOR:
                    old = chars[id].armor;
                    chars[id].armor = item;
                    g_EquipChanged = 1;
                    old += INV_TYPE_ARMOR_START;
                    item += INV_TYPE_ARMOR_START;
                    slots = GetPartySlotArmorMateriaSlots(g_EquipPartySlot);
                    for (n = 0; n < 8; n++) {
                        if (slots[n] == 0 && chars[id].materia_armor[n] != MATERIA_EMPTY) {
                            SysResetObtainedMateria();
                            SysAddMateriaReplacingLowest(chars[id].materia_armor[n]);
                            SysResetObtainedMateria();
                            chars[id].materia_armor[n] = MATERIA_EMPTY;
                        }
                    }
                    SysMenuAddItem(old | INV_STACK(1));
                    break;
                case EQUIP_KIND_ACCESSORY:
                    old = chars[id].accessory;
                    chars[id].accessory = item;
                    if (old != ACCESSORY_NONE) {
                        old += INV_TYPE_ACCESSORY_START;
                        SysMenuAddItem(old | INV_STACK(1));
                    }
                    item += INV_TYPE_ACCESSORY_START;
                    break;
                }
                SysMenuRemoveItem(item | INV_STACK(1));
                SysInitPlayerStatFromEquip(g_EquipPartySlot);
                SysInitPlayerStatFromMateria((u8)g_EquipPartySlot);
                SysCalcTotalLureGilPreempVal();
            } else if (g_Pad0KeysPressed & PAD_CROSS) {
                g_EquipState = EQUIP_STATE_SLOT;
            }
            break;
        }
    }
}

void EQIPMENU_Exit(void) {}

static void MateriaPlaySfx(u16 id) {
    g_AkaoCmd.opcode = AKAO_PLAY_MENU_SOUND;
    g_AkaoCmd.params[0] = id;
    g_AkaoCmd.params[1] = id;
    AkaoExec();
}

static u32 MateriaIsNegative(u32 x) { return x >> 31; }

static s32 MateriaAbs(s32 x) {
    if (x < 0) {
        x = -x;
    }
    return x;
}

// Lists the stat changes of the parsed materia.
static void MateriaDrawStats(void) {
    s32 i;
    s32 line;
    s32 color;

    for (i = 0, line = 0; i < 8; i++) {
        if (g_MateriaMenuInfo->statBonus[i] != 0) {
            if (MateriaIsNegative(g_MateriaMenuInfo->statBonus[i])) {
                SysMenuDrawSingleFontLetter(180, line * 11 + 152, FONT_MINUS, TEXT_WHITE);
                color = TEXT_RED;
            } else {
                SysMenuDrawSingleFontLetter(180, line * 11 + 152, FONT_PLUS, TEXT_WHITE);
                color = TEXT_YELLOW;
            }
            SysMenuDrawDigitsWithLeadingZeroes(188, line * 11 + 152, MateriaAbs(g_MateriaMenuInfo->statBonus[i]), 2,
                                               color);
            SysMenuDraw8widthFont(120, line * 11 + 152, g_MateriaText[MATERIA_TEXT_STATS + i], TEXT_WHITE);
            if (i >= 6) {
                SysMenuDrawSingleFontLetter(202, line * 11 + 152, FONT_PERCENT, TEXT_WHITE);
            }
            line++;
        }
    }
    SysMenuSetDrawMode(0, 1, 0x1F, NULL);
}

// Describes a materia: its element, stars, AP, abilities and stat changes. The
// Enemy Skill materia shows its known skills in a list that scrolls with frame.
static void MateriaDrawInfo(s32 materia, s32 frame, DRAWENV* env) {
    RECT rect;
    s32 id;
    u8* elements;
    s32 color;
    s32 i;
    s32 j;
    s32 line;
    s32 skill;
    s32 skills;
    s32 row;
    s32 scroll;
    u32 ap;

    id = MATERIA_ID(materia);
    if (materia == MATERIA_EMPTY) {
        return;
    }
    elements = SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_ELEMENTS, KERNEL_NAME);
    j = g_MateriaData[id].elementIndex;
    if (j < 9) {
        SysMenuDrawSingleLetter(38, 118, TEXT_YELLOW, (elements[j * 2 + 1] << 8) | elements[j * 2]);
    }
    SysMenuDrawString(30, 100, SysGetMateriaName(id), TEXT_WHITE);
    color = SysMenuGetMateriaColorByType(id);
    SysMenuDrawTexturedRect(16, 100, 128, 32, 16, 16, color, 0);
    if (id != MATERIA_MASTER_COMMAND && id != MATERIA_MASTER_MAGIC && id != MATERIA_MASTER_SUMMON &&
        id != MATERIA_ENEMY_SKILL) {
        for (i = 0; i < g_MateriaMenuInfo->maxStars; i++) {
            if (i < g_MateriaMenuInfo->stars) {
                SysMenuDrawTexturedRect(i * 15 + 124, 99, 144, 32, 16, 16, color, 0);
            } else {
                SysMenuDrawTexturedRect(i * 15 + 124, 99, 144, 48, 16, 16, color, 0);
            }
        }
        SysMenuDrawDigitsWithoutLeadingZeroes(150, 126, g_MateriaMenuInfo->apToNextStar, 7, TEXT_WHITE);
        SysMenuDraw8widthFont(60, 126, g_MateriaText[MATERIA_TEXT_NEXT_LEVEL], TEXT_CYAN);
        ap = MATERIA_AP(materia);
        if (ap != MATERIA_AP_MASTER) {
            SysMenuDrawDigitsWithoutLeadingZeroes(143, 114, ap, 8, TEXT_WHITE);
        } else {
            SysMenuDraw8widthFont(150, 114, g_MateriaText[MATERIA_TEXT_MASTER], TEXT_WHITE);
        }
        SysMenuDraw8widthFont(124, 114, g_MateriaText[MATERIA_TEXT_AP], TEXT_CYAN);
        SysMenuDraw8widthFont(8, 140, g_MateriaText[MATERIA_TEXT_ABILITIES], TEXT_CYAN);
        SysMenuDraw8widthFont(112, 140, g_MateriaText[MATERIA_TEXT_EQUIP_EFFECTS], TEXT_CYAN);
        SysMenuSetDrawMode(0, 1, 0x1F, NULL);
        switch (g_MateriaInfoType) {
        case MATERIA_ABILITY_MAGIC:
            for (i = 0, line = 0; i < 5; i++) {
                if (g_MateriaMenuInfo->attributes[i].value != 0xFF) {
                    color = g_MateriaMenuInfo->attributes[i].selected ? TEXT_WHITE : TEXT_GREY;
                    SysMenuDrawString(
                        24, line * 12 + 152,
                        SysKernGetString(KERNEL_TEXT_MAGIC, g_MateriaMenuInfo->attributes[i].value, KERNEL_NAME),
                        color);
                    line++;
                }
            }
            break;
        case MATERIA_ABILITY_SUMMON:
            SysMenuDrawString(20, 152,
                              SysKernGetString(KERNEL_TEXT_SUMMON, g_MateriaMenuInfo->attributes[0].value, KERNEL_NAME),
                              TEXT_WHITE);
            break;
        case MATERIA_ABILITY_COMMAND:
        case MATERIA_ABILITY_COMMAND2:
            for (i = 0, line = 0; i < 5; i++) {
                if (g_MateriaMenuInfo->attributes[i].value != 0xFF) {
                    color = g_MateriaMenuInfo->attributes[i].selected ? TEXT_WHITE : TEXT_GREY;
                    SysMenuDrawString(
                        24, line * 12 + 152,
                        SysKernGetString(KERNEL_TEXT_COMMAND, g_MateriaMenuInfo->attributes[i].value, KERNEL_NAME),
                        color);
                    line++;
                }
            }
            break;
        default:
            switch (id) {
            case MATERIA_MP_PLUS:
                SysMenuDraw8widthFont(18, 152, g_MateriaText[MATERIA_TEXT_MAX_MP_UP], TEXT_WHITE);
                SysMenuDrawDigitsWithoutLeadingZeroes(60, 152, g_MateriaMenuInfo->attributes[0].selected, 3,
                                                      TEXT_YELLOW);
                break;
            case MATERIA_HP_PLUS:
                SysMenuDraw8widthFont(18, 152, g_MateriaText[MATERIA_TEXT_MAX_HP_UP], TEXT_WHITE);
                SysMenuDrawDigitsWithoutLeadingZeroes(60, 152, g_MateriaMenuInfo->attributes[0].selected, 3,
                                                      TEXT_YELLOW);
                break;
            case MATERIA_SPEED_PLUS:
                SysMenuDraw8widthFont(18, 152, g_MateriaText[MATERIA_TEXT_SPEED_UP], TEXT_WHITE);
                SysMenuDrawDigitsWithoutLeadingZeroes(52, 152, g_MateriaMenuInfo->attributes[0].selected, 3,
                                                      TEXT_YELLOW);
                break;
            case MATERIA_MAGIC_PLUS:
                SysMenuDraw8widthFont(18, 152, g_MateriaText[MATERIA_TEXT_MAGIC_UP], TEXT_WHITE);
                SysMenuDrawDigitsWithoutLeadingZeroes(52, 152, g_MateriaMenuInfo->attributes[0].selected, 3,
                                                      TEXT_YELLOW);
                break;
            case MATERIA_LUCK_PLUS:
                SysMenuDraw8widthFont(18, 152, g_MateriaText[MATERIA_TEXT_LUCK_UP], TEXT_WHITE);
                SysMenuDrawDigitsWithoutLeadingZeroes(36, 152, g_MateriaMenuInfo->attributes[0].selected, 3,
                                                      TEXT_YELLOW);
                break;
            case MATERIA_COVER:
                SysMenuDraw8widthFont(18, 152, g_MateriaText[MATERIA_TEXT_COVER_UP], TEXT_WHITE);
                SysMenuDrawDigitsWithoutLeadingZeroes(44, 152, g_MateriaMenuInfo->attributes[0].selected, 3,
                                                      TEXT_YELLOW);
                break;
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
                SysMenuDraw8widthFont(18, 152, g_MateriaText[MATERIA_TEXT_EFFECTS + id], TEXT_WHITE);
                break;
            default:
                SysMenuDraw8widthFont(18, 152, SysGetMateriaName(id), TEXT_WHITE);
                break;
            }
            SysMenuSetDrawMode(0, 1, 0x1F, NULL);
            break;
        }
        MateriaDrawStats();
    } else {
        switch (id) {
        case MATERIA_MASTER_MAGIC:
            break;
        case MATERIA_MASTER_SUMMON:
            break;
        case MATERIA_ENEMY_SKILL:
            SysMenuSetDrawMode(0, 1, 0x1F, NULL);
            setRECT(&rect, 0, 5, 364, 219);
            SysMenuSetDrawenv(env, &rect);
            skills = materia >> 8;
            for (i = 0; i < 7; i++) {
                for (j = 0; j < 2; j++) {
                    skill = i * 2 + j + (frame / 12) * 2;
                    row = i * 12;
                    scroll = frame % 12 - 144;
                    if ((skills >> (skill % NUM_ENEMY_SKILLS)) & 1) {
                        SysMenuDrawString(
                            j != 0 ? 122 : 29, row - scroll,
                            SysKernGetString(KERNEL_TEXT_ENEMY_SKILL, skill % NUM_ENEMY_SKILLS, KERNEL_NAME),
                            TEXT_WHITE);
                    }
                }
            }
            setRECT(&rect, 24, 143, 180, 73);
            SysMenuSetDrawenv(env, &rect);
            setRECT(&rect, 24, 142, 180, 75);
            SysMenuDrawScrollbarTrack(&rect);
            for (i = 0; i < NUM_ENEMY_SKILLS; i++) {
                if ((skills >> i) & 1) {
                    SysMenuDrawTexturedRect((i % 12) * 15 + 24, (i / 12) * 13 + 115, 144, 32, 16, 16, color, 0);
                } else {
                    SysMenuDrawTexturedRect((i % 12) * 15 + 24, (i / 12) * 13 + 115, 144, 48, 16, 16, color, 0);
                }
            }
            SysMenuSetDrawMode(0, 1, 0x1F, NULL);
            break;
        }
    }
}

// Draws the window next to a spell list: the MP cost of the spell, how often it
// can be used with All and Quadra Magic, and the MP of the character.
static void MateriaDrawSpellCost(s32 x, s32 y, s32 slot, s32 partySlot, s32 type) {
    MagicRecord* list;

    x += 12;
    SysMenuDrawTexturedRect(x + 3, y, 0, 16, 40, 16, 1, 0);
    switch (type) {
    case SPELL_MAGIC:
        list = &g_ActiveCharacters[partySlot].enabledMagic[MAGIC_START];
        if (list[slot].id != MAGIC_NONE && list[slot].quadraAttacksLeft != 0) {
            SysMenuDrawTexturedRect(x + 11, y + 42, 120, 16, 8, 10, 7, 0);
        }
        break;
    case SPELL_SUMMON:
        list = &g_ActiveCharacters[partySlot].enabledMagic[SUMMON_START];
        if (list[slot].id != MAGIC_NONE && list[slot].quadraAttacksLeft != 0) {
            SysMenuDraw8widthFont(x + 3, y + 42, SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_ALL, KERNEL_NAME),
                                  TEXT_WHITE);
        }
        break;
    case SPELL_ENEMY_SKILL:
        list = &g_ActiveCharacters[partySlot].enabledMagic[ENEMY_SKILL_START];
        break;
    }
    if (list[slot].id != MAGIC_NONE) {
        if (type != SPELL_ENEMY_SKILL) {
            if (list[slot].allAttacksLeft != 0) {
                if (list[slot].allAttacksLeft != SPELL_COUNT_INFINITE) {
                    SysMenuDrawDigitsWithoutLeadingZeroes(x + 19, y + 30, list[slot].allAttacksLeft, 2, TEXT_WHITE, 0);
                } else {
                    SysMenuDrawTexturedRect(x + 19, y + 30, 144, 96, 16, 8, 6, 0);
                }
                SysMenuDrawTexturedRect(x + 35, y + 30, 120, 8, 8, 8, 7, 0);
                SysMenuDrawTexturedRect(x + 11, y + 30, 112, 16, 8, 10, 7, 0);
            }
            if (list[slot].quadraAttacksLeft != 0) {
                if (list[slot].quadraAttacksLeft != SPELL_COUNT_INFINITE) {
                    SysMenuDrawDigitsWithoutLeadingZeroes(x + 19, y + 42, list[slot].quadraAttacksLeft, 2, TEXT_WHITE,
                                                          0);
                } else {
                    SysMenuDrawTexturedRect(x + 19, y + 42, 144, 96, 16, 8, 6, 0);
                }
                SysMenuDrawTexturedRect(x + 35, y + 42, 120, 8, 8, 8, 7, 0);
            }
        }
        SysMenuDrawDigitsWithoutLeadingZeroes(x, y + 18, list[slot].mpCost, 3, TEXT_WHITE);
    }
    SysMenuDrawDigitsWithoutLeadingZeroes(x + 25, y + 18, g_ActiveCharacters[partySlot].mp, 3, TEXT_WHITE);
    SysMenuDrawTexturedRect(x + 21, y + 18, 216, 0, 4, 8, 1, 0);
}

static void MateriaSwapBounds(s32* a, s32* b) {
    s32 t = *a;

    *a = *b;
    *b = t;
}

// Sorts count entries with the two callbacks. The bounds of the parts still to
// be sorted are on a stack; the smaller part is done first. Returns 0 if the
// stack overflows.
static s32 MateriaQuicksort(s32* items, u32 count, SortCmp cmp, SortSwap swap) {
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
            MateriaSwapBounds(&j, &count);
            MateriaSwapBounds(&lo, &i);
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

static void MateriaSwap(s32* a, s32* b) {
    s32 t = *a;

    *a = *b;
    *b = t;
}

static s32 MateriaSign(s32 x) {
    if (x != 0) {
        return x < 0 ? -1 : 1;
    }
    return 0;
}

static s32 MateriaCompareByType(s16 a, s16 b, s32** items) {
    s16 typeA;
    s16 typeB;

    if ((*items)[a] == MATERIA_EMPTY) {
        typeA = 20000;
    } else {
        typeA = SysMenuGetMateriaColorByType((*items)[a]);
    }
    if ((*items)[b] == MATERIA_EMPTY) {
        typeB = 20000;
    } else {
        typeB = SysMenuGetMateriaColorByType((*items)[b]);
    }
    return MateriaSign(typeA - typeB);
}

static void MateriaSwapSlots(s16 a, s16 b, s32** items) { MateriaSwap(&(*items)[a], &(*items)[b]); }

static void MateriaArrange(s32 mode) {
    if (mode == 0) {
        MateriaQuicksort(Savemap.materia, MAX_MATERIA_COUNT, (SortCmp)MateriaCompareByType, (SortSwap)MateriaSwapSlots);
    }
}

static void MateriaDummy(void) {}

const char* MateriaGetDescription(s32 isMateria, s32 id) {
    const char* text;

    switch (isMateria) {
    case 1:
        text = SysKernGetString(KERNEL_TEXT_MATERIA, id, KERNEL_DESCRIPTION);
        break;
    case 0:
        text = SysKernGetString(KERNEL_TEXT_COMMAND, id, KERNEL_DESCRIPTION);
        break;
    }
    return text;
}

// Draws the battle commands of the character, four in a column.
static void MateriaDrawCommands(void) {
    RECT rect;
    MenuRect window;
    ActiveCharacterData* chr;
    s32 columns;
    s32 i;
    s32 j;
    s32 offset;
    s32 single;
    s32 x;
    s32 zero;
    s32 id;

    chr = &g_ActiveCharacters[g_MateriaPartySlot];
    columns = chr->commandColumns;
    for (i = 0; i < columns; i++) {
        single = columns < 2;
        x = i * 44 + 6;
        zero = 0;
        for (j = 0; j < 4; j++) {
            id = chr->commandMenu[j + i * 4].id;
            if (id != 0xFF) {
                offset = zero;
                if (!single) {
                    offset = (i > 0) ? 8 : 0;
                }
                SysMenuDraw8widthFont(g_MateriaCommandWindows[0].x + x + offset,
                                      g_MateriaCommandWindows[0].y + j * 12 + 7,
                                      SysKernGetString(KERNEL_TEXT_COMMAND, id, KERNEL_NAME), TEXT_WHITE);
            }
        }
    }
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, 0x7F, &rect);
    SysMenuSetWindowRect(&window, g_MateriaCommandWindows[0].x, g_MateriaCommandWindows[0].y,
                         g_MateriaCommandWidths[columns - 1], g_MateriaCommandWindows[0].h);
    SysMenuDrawWindow(&window);
}

static inline s32 MateriaHasAll(MagicRecord* spell) {
    if ((spell->quadraAttacksLeft != 0 || spell->allAttacksLeft != 0) &&
        (spell->targetFlags & (TARGET_MULTIPLE_DEFAULT | TARGET_TOGGLE_MULTIPLE)) ==
            (TARGET_MULTIPLE_DEFAULT | TARGET_TOGGLE_MULTIPLE)) {
        return 1;
    }
    return 0;
}

// The spells of the character, those that work with All have a mark.
static void MateriaDrawMagicList(AttackData* attacks) {
    RECT rect;
    MenuRect costWindow;
    MenuScrollbar bar;
    s32 rows;
    s32 i;
    s32 j;
    s32 x;
    s32 y;
    s32 first;
    MagicRecord* list;
    s32 id;
    MagicRecord* spell;

    setRECT(&rect, 0, 5, 364, 219);
    SysMenuSetDrawenv(&g_MenuDrawEnvs[g_MenuRenderBufferIndex], &rect);
    bar.visibleRows = 3;
    bar.totalRows = 18;
    bar.topRow = g_MateriaMenuTables[MATERIA_STATE_MAGIC].rowOffset;
    bar.track.x = g_MateriaCommandWindows[1].x + 238;
    bar.track.y = g_MateriaCommandWindows[1].y + 3;
    bar.track.w = 10;
    bar.track.h = 50;
    SysMenuDrawScrollbar(&bar);
    rows = 4;
    list = &g_ActiveCharacters[g_MateriaPartySlot].enabledMagic[MAGIC_START];
    if (g_MateriaMenuTables[MATERIA_STATE_MAGIC].scrolling == 0) {
        rows = 3;
    }
    first = g_MateriaMenuTables[MATERIA_STATE_MAGIC].rowOffset * 3;
    for (i = 0; i < rows; i++) {
        for (j = 0; j < 3; j++) {
            id = list[i * 3 + j + first].id;
            x = j * 78 + 24;
            y = i * 16 + 6;
            if (id != MAGIC_NONE) {
                SysMenuDrawString(g_MateriaCommandWindows[1].x + x,
                                  g_MateriaCommandWindows[1].y + y +
                                      g_MateriaMenuTables[MATERIA_STATE_MAGIC].scrollAnimY * 4,
                                  SysKernGetString(KERNEL_TEXT_MAGIC, id, KERNEL_NAME), TEXT_WHITE);
            }
        }
    }
    for (i = 0; i < rows; i++) {
        for (j = 0; j < 3; j++) {
            spell = (MagicRecord*)((i * 3 + (j + first)) * sizeof(MagicRecord) + (s32)list);
            x = j * 78 + 68;
            y = i * 16 + 8;
            if (spell->id != MAGIC_NONE && MateriaHasAll(spell)) {
                SysMenuDrawTexturedRect(g_MateriaCommandWindows[1].x + x,
                                        g_MateriaCommandWindows[1].y + y +
                                            g_MateriaMenuTables[MATERIA_STATE_MAGIC].scrollAnimY * 4,
                                        128, 8, 8, 8, 2, 0);
            }
        }
    }
    setRECT(&rect, 0, g_MateriaCommandWindows[1].y + 3, 364, g_MateriaCommandWindows[1].h - 6);
    SysMenuSetDrawenv(&g_MenuDrawEnvs[g_MenuRenderBufferIndex], &rect);
    i = g_MateriaCommandWindows[1].y;
    j = g_MateriaCommandWindows[1].x + g_MateriaCommandWindows[1].w;
    MateriaDrawSpellCost(j, i,
                         g_MateriaMenuTables[MATERIA_STATE_MAGIC].column +
                             g_MateriaMenuTables[MATERIA_STATE_MAGIC].row * 3 +
                             g_MateriaMenuTables[MATERIA_STATE_MAGIC].rowOffset * 3,
                         g_MateriaPartySlot, SPELL_MAGIC);
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, 0x7F, &rect);
    SysMenuDrawWindow(&g_MateriaCommandWindows[1]);
    SysMenuSetWindowRect(&costWindow, j, i, g_MateriaCommandWindows[2].w, g_MateriaCommandWindows[2].h);
    SysMenuDrawWindow(&costWindow);
}

static void MateriaDrawSummonList(AttackData* attacks) {
    RECT rect;
    MenuRect costWindow;
    MenuScrollbar bar;
    MagicRecord* list;
    s32 rows;
    s32 i;
    s32 j;
    s32 x;
    s32 y;
    s32 first;
    s32 id;

    setRECT(&rect, 0, 5, 364, 219);
    SysMenuSetDrawenv(&g_MenuDrawEnvs[g_MenuRenderBufferIndex], &rect);
    bar.visibleRows = 3;
    bar.totalRows = 8;
    bar.topRow = g_MateriaMenuTables[MATERIA_STATE_SUMMON].rowOffset;
    bar.track.x = g_MateriaCommandWindows[1].x + 238;
    bar.track.y = g_MateriaCommandWindows[1].y + 3;
    bar.track.w = 10;
    bar.track.h = 50;
    SysMenuDrawScrollbar(&bar);
    rows = 4;
    list = &g_ActiveCharacters[g_MateriaPartySlot].enabledMagic[SUMMON_START];
    if (g_MateriaMenuTables[MATERIA_STATE_SUMMON].scrolling == 0) {
        rows = 3;
    }
    first = g_MateriaMenuTables[MATERIA_STATE_SUMMON].rowOffset * 2;
    for (i = 0; i < rows; i++) {
        for (j = 0; j < 2; j++) {
            x = j * 120 + 24;
            y = i * 16 + 6;
            id = list[i * 2 + j + first].id;
            if (id != MAGIC_NONE) {
                SysMenuDrawString(g_MateriaCommandWindows[1].x + x,
                                  g_MateriaCommandWindows[1].y + y +
                                      g_MateriaMenuTables[MATERIA_STATE_SUMMON].scrollAnimY * 4,
                                  SysKernGetString(KERNEL_TEXT_SUMMON, id, KERNEL_NAME), TEXT_WHITE);
            }
        }
    }
    setRECT(&rect, 0, g_MateriaCommandWindows[1].y + 3, 364, g_MateriaCommandWindows[1].h - 6);
    SysMenuSetDrawenv(&g_MenuDrawEnvs[g_MenuRenderBufferIndex], &rect);
    i = g_MateriaCommandWindows[1].y;
    j = g_MateriaCommandWindows[1].x + g_MateriaCommandWindows[1].w;
    MateriaDrawSpellCost(j, i,
                         g_MateriaMenuTables[MATERIA_STATE_SUMMON].column +
                             g_MateriaMenuTables[MATERIA_STATE_SUMMON].row * 2 +
                             g_MateriaMenuTables[MATERIA_STATE_SUMMON].rowOffset * 2,
                         g_MateriaPartySlot, SPELL_SUMMON);
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, 0x7F, &rect);
    SysMenuDrawWindow(&g_MateriaCommandWindows[1]);
    SysMenuSetWindowRect(&costWindow, j, i, g_MateriaCommandWindows[2].w, g_MateriaCommandWindows[2].h);
    SysMenuDrawWindow(&costWindow);
}

static void MateriaDrawEnemySkillList(AttackData* attacks) {
    RECT rect;
    MenuRect costWindow;
    MenuScrollbar bar;
    MagicRecord* list;
    s32 rows;
    s32 i;
    s32 j;
    s32 x;
    s32 y;
    s32 first;
    s32 id;

    setRECT(&rect, 0, 5, 364, 219);
    SysMenuSetDrawenv(&g_MenuDrawEnvs[g_MenuRenderBufferIndex], &rect);
    bar.visibleRows = 3;
    bar.totalRows = 12;
    bar.topRow = g_MateriaMenuTables[MATERIA_STATE_ENEMY_SKILL].rowOffset;
    bar.track.x = g_MateriaCommandWindows[1].x + 238;
    bar.track.y = g_MateriaCommandWindows[1].y + 3;
    bar.track.w = 10;
    bar.track.h = 50;
    SysMenuDrawScrollbar(&bar);
    rows = 4;
    list = &g_ActiveCharacters[g_MateriaPartySlot].enabledMagic[ENEMY_SKILL_START];
    if (g_MateriaMenuTables[MATERIA_STATE_ENEMY_SKILL].scrolling == 0) {
        rows = 3;
    }
    first = g_MateriaMenuTables[MATERIA_STATE_ENEMY_SKILL].rowOffset * 2;
    for (i = 0; i < rows; i++) {
        for (j = 0; j < 2; j++) {
            x = j * 120 + 24;
            y = i * 16 + 6;
            id = list[i * 2 + j + first].id;
            if (id != MAGIC_NONE) {
                SysMenuDrawString(g_MateriaCommandWindows[1].x + x,
                                  g_MateriaCommandWindows[1].y + y +
                                      g_MateriaMenuTables[MATERIA_STATE_ENEMY_SKILL].scrollAnimY * 4,
                                  SysKernGetString(KERNEL_TEXT_ENEMY_SKILL, id, KERNEL_NAME), TEXT_WHITE);
            }
        }
    }
    setRECT(&rect, 0, g_MateriaCommandWindows[1].y + 3, 364, g_MateriaCommandWindows[1].h - 6);
    SysMenuSetDrawenv(&g_MenuDrawEnvs[g_MenuRenderBufferIndex], &rect);
    i = g_MateriaCommandWindows[1].y;
    j = g_MateriaCommandWindows[1].x + g_MateriaCommandWindows[1].w;
    MateriaDrawSpellCost(j, i,
                         g_MateriaMenuTables[MATERIA_STATE_ENEMY_SKILL].column +
                             g_MateriaMenuTables[MATERIA_STATE_ENEMY_SKILL].row * 2 +
                             g_MateriaMenuTables[MATERIA_STATE_ENEMY_SKILL].rowOffset * 2,
                         g_MateriaPartySlot, SPELL_ENEMY_SKILL);
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, 0x7F, &rect);
    SysMenuDrawWindow(&g_MateriaCommandWindows[1]);
    SysMenuSetWindowRect(&costWindow, j, i, g_MateriaCommandWindows[2].w, g_MateriaCommandWindows[2].h);
    SysMenuDrawWindow(&costWindow);
}

// Takes All away from the spells that can't have several targets.
static void MateriaClearSingleTargetAll(void) {
    s32 i;
    s32 j;

    for (i = 0; i < NUM_PARTY; i++) {
        MagicRecord* magic = g_ActiveCharacters[i].enabledMagic;
        for (j = 0; j < NUM_MAGICS; j++) {
            if (magic[j].id != MAGIC_NONE && magic[j].quadraAttacksLeft != 0 &&
                (magic[j].targetFlags & (TARGET_MULTIPLE_DEFAULT | TARGET_TOGGLE_MULTIPLE)) !=
                    (TARGET_MULTIPLE_DEFAULT | TARGET_TOGGLE_MULTIPLE)) {
                magic[j].quadraAttacksLeft = 0;
            }
        }
    }
}

// Draws the materia slots of a weapon or armor with the materia in them.
static void MateriaDrawSlots(s32 x, s32 y, u8* slots, Materia* materia) {
    RECT rect;
    s32 i;

    for (i = 0; i < NUM_MATERIA_ROW; i++) {
        if (slots[i] != SLOT_NONE && (slots[i] == SLOT_LINK_RIGHT || slots[i] == SLOT_GROWTH_LINK_RIGHT)) {
            SysMenuDrawTexturedRect(x + i * 16 - 8, y, 112, 48, 16, 16, 1, 0);
        }
    }
    for (i = 0; i < NUM_MATERIA_ROW; i++) {
        if (slots[i] != SLOT_NONE) {
            if (materia[i].materiaId != 0xFF) {
                SysMenuDrawTexturedRect(x + i * 16, y, 128, 32, 16, 16,
                                        SysMenuGetMateriaColorByType(materia[i].materiaId), 1);
            }
            if (slots[i] >= SLOT_GROWTH) {
                SysMenuDrawTexturedRect(x + i * 16, y, 128, 48, 16, 16, 1, 0);
            } else {
                SysMenuDrawTexturedRect(x + i * 16, y, 112, 32, 16, 16, 1, 0);
            }
        }
    }
    SysMenuSetDrawMode(0, 1, 0x3F, NULL);
    setRECT(&rect, x - 2, y, 128, 11);
    SysMenuDrawScrollbarTrack(&rect);
    SysMenuSetDrawMode(0, 1, 0x1F, NULL);
}

void MATERIA_Init(void) {
    s32 i;

    g_MateriaState = MATERIA_STATE_SLOT;
    g_MateriaPartySlot = g_MenuPartySlot;
    SysMenuSetCursorMovement(&g_MateriaMenuTables[MATERIA_STATE_PANEL], 0, 0, 1, 2, 0, 0, 1, 2, 0, 0, 0, 1, 0);
    SysMenuSetCursorMovement(&g_MateriaMenuTables[MATERIA_STATE_SLOT], 0, 0, 8, 2, 0, 0, 8, 2, 0, 0, 0, 0, 0);
    SysMenuSetCursorMovement(&g_MateriaMenuTables[MATERIA_STATE_INVENTORY], 0, 0, 1, 10, 0, 0, 1, MAX_MATERIA_COUNT, 0,
                             0, 0, 0, 0);
    for (i = 0; i < NUM_PARTY; i++) {
        SysInitPlayerStatFromEquip(i);
        SysInitPlayerStatFromMateria((u8)i);
    }
    SysCalcTotalLureGilPreempVal();
    MateriaModelInit(115, 157);
    g_EquipMenuOpen = 1;
}

// Draws the cursors of the current state, a blinking one for the state before
// it, and the description of the command or spell.
static s32 MateriaDrawCursor(s32 frame) {
    RECT rect;
    s32 i;
    s32 y0;
    s32 y1;
    s32 y2;
    s32 x;
    s32 id;
    ActiveCharacterData* chr = &g_ActiveCharacters[g_MateriaPartySlot];

    switch (g_MateriaState) {
    case MATERIA_STATE_PANEL:
        SysMenuDrawCursor(138, g_MateriaMenuTables[MATERIA_STATE_PANEL].row * 24 + 34);
        break;
    case MATERIA_STATE_SLOT:
        SysMenuDrawCursor(g_MateriaMenuTables[MATERIA_STATE_SLOT].column * 16 + 188,
                          g_MateriaMenuTables[MATERIA_STATE_SLOT].row * 24 + 34);
        break;
    case MATERIA_STATE_INVENTORY:
        if (frame & 2) {
            SysMenuDrawCursor(g_MateriaMenuTables[MATERIA_STATE_SLOT].column * 16 + 188,
                              g_MateriaMenuTables[MATERIA_STATE_SLOT].row * 24 + 34);
        }
        SysMenuDrawCursor(208, g_MateriaMenuTables[MATERIA_STATE_INVENTORY].row * 12 + 100);
        break;
    case MATERIA_STATE_COMMAND:
        if (frame & 2) {
            SysMenuDrawCursor(138, g_MateriaMenuTables[MATERIA_STATE_PANEL].row * 24 + 34);
        }
        x = g_MateriaCommandWindows[0].x + (s16)(g_MateriaMenuTables[MATERIA_STATE_COMMAND].column * 44 - 20);
        if (g_MateriaMenuTables[MATERIA_STATE_COMMAND].column != 0) {
            x += 8;
        }
        SysMenuDrawCursor(x, g_MateriaCommandWindows[0].y +
                                 (s16)(g_MateriaMenuTables[MATERIA_STATE_COMMAND].row * 12 + 8));
        id = chr->commandMenu[g_MateriaMenuTables[MATERIA_STATE_COMMAND].row +
                              g_MateriaMenuTables[MATERIA_STATE_COMMAND].column * 4]
                 .id;
        if (id != 0xFF) {
            SysMenuDrawString(16, g_MateriaWindows[1].y + 6,
                              SysKernGetString(KERNEL_TEXT_COMMAND, id, KERNEL_DESCRIPTION), TEXT_WHITE);
        }
        break;
    case MATERIA_STATE_MAGIC:
        if (frame & 2) {
            SysMenuDrawCursor(138, g_MateriaMenuTables[MATERIA_STATE_PANEL].row * 24 + 34);
        }
        x = g_MateriaCommandWindows[1].x + (s16)(g_MateriaMenuTables[MATERIA_STATE_MAGIC].column * 78);
        y0 = g_MateriaMenuTables[MATERIA_STATE_MAGIC].row * 16;
        y0 += 8;
        SysMenuDrawCursor(x, g_MateriaCommandWindows[1].y + y0);
        id = chr->enabledMagic[g_MateriaMenuTables[MATERIA_STATE_MAGIC].column +
                               g_MateriaMenuTables[MATERIA_STATE_MAGIC].row * 3 +
                               g_MateriaMenuTables[MATERIA_STATE_MAGIC].rowOffset * 3]
                 .id;
        if (id != MAGIC_NONE) {
            SysMenuDrawString(16, g_MateriaWindows[1].y + 6,
                              SysKernGetString(KERNEL_TEXT_MAGIC, id, KERNEL_DESCRIPTION), TEXT_WHITE);
        }
        break;
    case MATERIA_STATE_SUMMON:
        if (frame & 2) {
            SysMenuDrawCursor(138, g_MateriaMenuTables[MATERIA_STATE_PANEL].row * 24 + 34);
        }
        x = g_MateriaCommandWindows[1].x + (s16)(g_MateriaMenuTables[MATERIA_STATE_SUMMON].column * 120);
        y1 = g_MateriaMenuTables[MATERIA_STATE_SUMMON].row * 16;
        y1 += 8;
        SysMenuDrawCursor(x, g_MateriaCommandWindows[1].y + y1);
        id = chr->enabledMagic[g_MateriaMenuTables[MATERIA_STATE_SUMMON].column +
                               (s16)(g_MateriaMenuTables[MATERIA_STATE_SUMMON].row * 2 + SUMMON_START) +
                               g_MateriaMenuTables[MATERIA_STATE_SUMMON].rowOffset * 2]
                 .id;
        if (id != MAGIC_NONE) {
            SysMenuDrawString(16, g_MateriaWindows[1].y + 6,
                              SysKernGetString(KERNEL_TEXT_SUMMON, id, KERNEL_DESCRIPTION), TEXT_WHITE);
        }
        break;
    case MATERIA_STATE_ENEMY_SKILL:
        if (frame & 2) {
            SysMenuDrawCursor(138, g_MateriaMenuTables[MATERIA_STATE_PANEL].row * 24 + 34);
        }
        x = g_MateriaCommandWindows[1].x + (s16)(g_MateriaMenuTables[MATERIA_STATE_ENEMY_SKILL].column * 120);
        y2 = g_MateriaMenuTables[MATERIA_STATE_ENEMY_SKILL].row * 16;
        y2 += 8;
        SysMenuDrawCursor(g_MateriaCommandWindows[1].x +
                              (s16)(g_MateriaMenuTables[MATERIA_STATE_ENEMY_SKILL].column * 120),
                          g_MateriaCommandWindows[1].y + y2);
        id = chr->enabledMagic[g_MateriaMenuTables[MATERIA_STATE_ENEMY_SKILL].column +
                               (s16)(g_MateriaMenuTables[MATERIA_STATE_ENEMY_SKILL].row * 2 + ENEMY_SKILL_START) +
                               g_MateriaMenuTables[MATERIA_STATE_ENEMY_SKILL].rowOffset * 2]
                 .id;
        if (id != MAGIC_NONE) {
            SysMenuDrawString(16, g_MateriaWindows[1].y + 6,
                              SysKernGetString(KERNEL_TEXT_ENEMY_SKILL, id, KERNEL_DESCRIPTION), TEXT_WHITE);
        }
        break;
    case MATERIA_STATE_DISCARD:
        SysMenuDrawCursor(208, g_MateriaMenuTables[MATERIA_STATE_DISCARD].row * 12 + 100);
    case MATERIA_STATE_ARRANGE:
        if (g_MateriaState != MATERIA_STATE_DISCARD || (frame & 2)) {
            SysMenuDrawCursor(g_MateriaWindows[5].x - 18,
                              g_MateriaWindows[5].y + (s16)(g_MateriaMenuTables[MATERIA_STATE_ARRANGE].row * 12 + 5));
        }
        for (i = 0; i < 3; i++) {
            SysMenuDraw8widthFont(g_MateriaWindows[5].x + 8, g_MateriaWindows[5].y + i * 12 + 6,
                                  g_MateriaText[MATERIA_TEXT_ARRANGE_MENU + i], TEXT_WHITE);
        }
        setRECT(&rect, 0, 0, 256, 256);
        SysMenuSetDrawMode(0, 1, 0x7F, &rect);
        SysMenuDrawWindow(&g_MateriaWindows[5]);
        break;
    case MATERIA_STATE_DISCARD_CONFIRM:
        if (frame & 2) {
            SysMenuDrawCursor(208, g_MateriaMenuTables[MATERIA_STATE_DISCARD].row * 12 + 100);
        }
        SysMenuDrawCursor(g_MateriaWindows[6].x + 32,
                          g_MateriaWindows[6].y +
                              (s16)(g_MateriaMenuTables[MATERIA_STATE_DISCARD_CONFIRM].row * 12 + 24));
        SysMenuDrawString(g_MateriaWindows[6].x + 8, g_MateriaWindows[6].y + 6, g_MateriaDiscardText[0], TEXT_WHITE);
        SysMenuDrawString(g_MateriaWindows[6].x + 64, g_MateriaWindows[6].y + 21, g_MateriaDiscardText[1], TEXT_WHITE);
        SysMenuDrawString(g_MateriaWindows[6].x + 64, g_MateriaWindows[6].y + 34, g_MateriaDiscardText[2], TEXT_WHITE);
        SysMenuDrawWindow(&g_MateriaWindows[6]);
        break;
    }
}

// Describes the materia under the cursor and remembers it in g_MateriaSelectedId.
static s32 MateriaDrawDescription(void) {
    s32 id;

    g_MateriaSelectedId = -1;
    switch (g_MateriaState) {
    case MATERIA_STATE_SLOT:
        SysMenuDebugMark(0x80);
        switch (g_MateriaMenuTables[MATERIA_STATE_SLOT].row) {
        case MATERIA_SLOTS_WEAPON:
            id = g_MateriaParty[g_MateriaCharId].materia_weapon[g_MateriaMenuTables[MATERIA_STATE_SLOT].column];
            if (id != MATERIA_EMPTY) {
                SysMenuDrawString(16, g_MateriaWindows[1].y + 6, MateriaGetDescription(1, MATERIA_ID(id)), TEXT_WHITE);
            }
            g_MateriaSelectedId = MATERIA_ID(
                g_MateriaParty[g_MateriaCharId].materia_weapon[g_MateriaMenuTables[MATERIA_STATE_SLOT].column]);
            break;
        case MATERIA_SLOTS_ARMOR:
            id = g_MateriaParty[g_MateriaCharId].materia_armor[g_MateriaMenuTables[MATERIA_STATE_SLOT].column];
            if (id != MATERIA_EMPTY) {
                SysMenuDrawString(16, g_MateriaWindows[1].y + 6, MateriaGetDescription(1, MATERIA_ID(id)), TEXT_WHITE);
            }
            g_MateriaSelectedId = MATERIA_ID(
                g_MateriaParty[g_MateriaCharId].materia_armor[g_MateriaMenuTables[MATERIA_STATE_SLOT].column]);
            break;
        }
        break;
    case MATERIA_STATE_COMMAND:
        break;
    case MATERIA_STATE_INVENTORY:
        SysMenuDebugMark(0x80);
        id = Savemap.materia[CURSOR_ROW(g_MateriaMenuTables[MATERIA_STATE_INVENTORY])];
        if (id != MATERIA_EMPTY) {
            SysMenuDrawString(16, g_MateriaWindows[1].y + 6, MateriaGetDescription(1, MATERIA_ID(id)), TEXT_WHITE);
        }
        g_MateriaSelectedId = MATERIA_ID(Savemap.materia[CURSOR_ROW(g_MateriaMenuTables[MATERIA_STATE_INVENTORY])]);
        break;
    }
}

// Draws the details of the inventory materia under the cursor of a state.
static void MateriaDrawListInfo(s32 state) {
    g_MateriaInfoMode = 1;
    SysParseMateriaEquip(Savemap.materia[CURSOR_ROW(g_MateriaMenuTables[state])]);
    MateriaDrawInfo(Savemap.materia[CURSOR_ROW(g_MateriaMenuTables[state])], g_MateriaFrame,
                    &g_MenuDrawEnvs[g_MenuRenderBufferIndex]);
}

// Draws the materia inventory with the scroll position of a state.
static void MateriaDrawInventory(s32 state) {
    RECT rect;
    s32 i;
    s32 rows;
    s32 color;

    SysMenuSavePoly();
    SysMenuSetPoly(g_MateriaPolyBuffer[g_MenuRenderBufferIndex]);
    SysMenuDebugMark(10);
    setRECT(&rect, 0, 5, 364, 219);
    SysMenuSetDrawenv(&g_MenuDrawEnvs[g_MenuRenderBufferIndex], &rect);
    rows = 10;
    if (g_MateriaMenuTables[state].scrolling != 0) {
        rows = 11;
    }
    for (i = 0; i < rows; i++) {
        if (Savemap.materia[i + g_MateriaMenuTables[state].rowOffset] != MATERIA_EMPTY) {
            SysMenuDrawString(246, i * 12 + 98 + g_MateriaMenuTables[state].scrollAnimY * 3,
                              SysGetMateriaName(MATERIA_ID(Savemap.materia[i + g_MateriaMenuTables[state].rowOffset])),
                              TEXT_WHITE);
        }
    }
    g_MateriaScrollbar.visibleRows = 10;
    g_MateriaScrollbar.totalRows = MAX_MATERIA_COUNT;
    g_MateriaScrollbar.topRow = g_MateriaMenuTables[state].rowOffset;
    g_MateriaScrollbar.track.x = 352;
    g_MateriaScrollbar.track.y = 97;
    g_MateriaScrollbar.track.w = 10;
    g_MateriaScrollbar.track.h = 121;
    SysMenuDrawScrollbar(&g_MateriaScrollbar);
    for (i = 0; i < rows; i++) {
        color = SysMenuGetMateriaColorByType(MATERIA_ID(Savemap.materia[i + g_MateriaMenuTables[state].rowOffset]));
        if (Savemap.materia[i + g_MateriaMenuTables[state].rowOffset] != MATERIA_EMPTY) {
            SysMenuDrawTexturedRect(232, i * 12 + 98 + g_MateriaMenuTables[state].scrollAnimY * 3, 128, 32, 16, 16,
                                    color, 0);
        }
    }
    SysMenuSetDrawMode(0, 1, 0x3F, NULL);
    setRECT(&rect, 0, 97, 364, 121);
    SysMenuSetDrawenv(&g_MenuDrawEnvs[g_MenuRenderBufferIndex], &rect);
    SysMenuRestorePoly();
}

// Draws what is below the equipment: the details of a materia with the
// inventory, or the commands with a list of spells.
static s32 MateriaDrawPanels(void) {
    s32 unused[2];

    switch (g_MateriaState) {
    case MATERIA_STATE_SLOT:
        MateriaDummy();
        SysMenuDebugMark(10);
        g_MateriaInfoMode = 1;
        switch (g_MateriaMenuTables[MATERIA_STATE_SLOT].row) {
        case MATERIA_SLOTS_WEAPON:
            SysParseMateriaEquip(
                g_MateriaParty[g_MateriaCharId].materia_weapon[g_MateriaMenuTables[MATERIA_STATE_SLOT].column]);
            MateriaDrawInfo(
                g_MateriaParty[g_MateriaCharId].materia_weapon[g_MateriaMenuTables[MATERIA_STATE_SLOT].column],
                g_MateriaFrame, &g_MenuDrawEnvs[g_MenuRenderBufferIndex]);
            break;
        case MATERIA_SLOTS_ARMOR:
            SysParseMateriaEquip(
                g_MateriaParty[g_MateriaCharId].materia_armor[g_MateriaMenuTables[MATERIA_STATE_SLOT].column]);
            MateriaDrawInfo(
                g_MateriaParty[g_MateriaCharId].materia_armor[g_MateriaMenuTables[MATERIA_STATE_SLOT].column],
                g_MateriaFrame, &g_MenuDrawEnvs[g_MenuRenderBufferIndex]);
            break;
        }
        SysMenuSetDrawMode(0, 1, 0x3F, NULL);
        break;
    case MATERIA_STATE_INVENTORY:
        MateriaDrawListInfo(MATERIA_STATE_INVENTORY);
        MateriaDrawInventory(MATERIA_STATE_INVENTORY);
        break;
    case MATERIA_STATE_PANEL:
        if (g_MateriaMenuTables[MATERIA_STATE_PANEL].row == 0) {
            MateriaDrawCommands();
        }
    case MATERIA_STATE_ARRANGE:
    case MATERIA_STATE_DISCARD:
    case MATERIA_STATE_DISCARD_CONFIRM:
        if (g_MateriaMenuTables[MATERIA_STATE_PANEL].row != 0) {
            if (g_MateriaState != MATERIA_STATE_PANEL && g_MateriaState != MATERIA_STATE_ARRANGE) {
                MateriaDrawListInfo(MATERIA_STATE_DISCARD);
            }
            MateriaDrawInventory(MATERIA_STATE_DISCARD);
        }
        break;
    case MATERIA_STATE_COMMAND:
        MateriaDrawCommands();
        break;
    default:
        MateriaDrawCommands();
        switch (g_MateriaCommands[g_MateriaMenuTables[MATERIA_STATE_COMMAND].column * 4 +
                                  g_MateriaMenuTables[MATERIA_STATE_COMMAND].row]
                    .initialCursorAction) {
        case COMMAND_ACTION_MAGIC:
        case COMMAND_ACTION_W_MAGIC:
            MateriaDrawMagicList(&g_AttackTable[MAGIC_START]);
            break;
        case COMMAND_ACTION_SUMMON:
        case COMMAND_ACTION_W_SUMMON:
            MateriaDrawSummonList(&g_AttackTable[SUMMON_START]);
            break;
        case COMMAND_ACTION_ENEMY_SKILL:
            MateriaDrawEnemySkillList(&g_AttackTable[ENEMY_SKILL_START]);
            break;
        }
        break;
    }
}

static void MateriaDrawCharacter(void) {
    RECT rect;

    SysMenuDrawPartyStatus(62, 19, g_MateriaPartySlot);
    SysMenuDrawAvatar(10, 14, 48, 48, 0, g_MateriaPartySlot * 48 + 56, 48, 48, g_MateriaPartySlot + 13, 0);
    setRECT(&rect, 0, 0, 256, 256);
    SysMenuSetDrawMode(0, 1, 0x7F, &rect);
}

s32 MATERIA_Update(s32 frame) {
    RECT rect;
    s32 i;
    s32 locked;
    s32 column;
    s32 row;
    s32 dx;
    s32 dy;
    s32 m;
    u8* slots;

    g_MateriaFrame = frame;
    if ((frame & 0xFF) == 0) {
        MateriaIdle();
    }
    locked = Savemap.memory_bank_3[0x6F] & EQUIPMENT_LOCKED;
    g_MateriaInfo = g_MateriaMenuInfo = g_MateriaInfoBuffer;
    for (i = 0; i < 0x80; i++) {
        g_MateriaInfoBuffer[0x80] = 0xFF;
    }
    g_MateriaCommands = g_ActiveCharacters[g_MateriaPartySlot].commandMenu;
    g_MateriaCharId = g_BattleCharIdToCharId[Savemap.partyID[g_MateriaPartySlot]];
    g_MateriaParty = Savemap.party;
    SysMenuDrawMenuList(g_MenuRenderBufferIndex);
    MateriaDrawCursor(g_MateriaFrame);
    MateriaDrawDescription();
    MateriaDrawPanels();
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, 0x7F, &rect);
    MateriaDrawCharacter();
    SysMenuDebugMark(10);
    SysMenuDrawString(186, 20, SysGetItemName(g_MateriaParty[g_MateriaCharId].weapon + INV_TYPE_WEAPON_START),
                      TEXT_WHITE);
    SysMenuDrawString(186, 44, SysGetItemName(g_MateriaParty[g_MateriaCharId].armor + INV_TYPE_ARMOR_START),
                      TEXT_WHITE);
    SysMenuDraw8widthFont(154, 23, g_MateriaText[MATERIA_TEXT_WEAPON], TEXT_CYAN);
    SysMenuDraw8widthFont(154, 47, g_MateriaText[MATERIA_TEXT_ARMOR], TEXT_CYAN);
    SysMenuDraw8widthFont(162, 35, g_MateriaText[MATERIA_TEXT_CHECK], TEXT_WHITE);
    SysMenuDraw8widthFont(162, 59, g_MateriaText[MATERIA_TEXT_ARRANGE], locked == 0 ? TEXT_WHITE : TEXT_GREY);
    MateriaDrawSlots(214, 32, g_WeaponTable[g_MateriaParty[g_MateriaCharId].weapon].materiaSlot,
                     (Materia*)g_MateriaParty[g_MateriaCharId].materia_weapon);
    MateriaDrawSlots(214, 56, g_ArmorTable[g_MateriaParty[g_MateriaCharId].armor].materiaSlot,
                     (Materia*)g_MateriaParty[g_MateriaCharId].materia_armor);
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, 0x7F, &rect);
    for (i = 0; i < 2; i++) {
        SysMenuDrawWindow(&g_MateriaWindows[i]);
    }
    switch (g_MateriaState) {
    case MATERIA_STATE_SLOT:
    case MATERIA_STATE_INVENTORY:
    case MATERIA_STATE_ARRANGE:
    case MATERIA_STATE_DISCARD:
    draw:
        SysMenuDrawWindow(&g_MateriaWindows[2]);
        SysMenuDrawWindow(&g_MateriaWindows[3]);
        break;
    default:
        if (g_MateriaMenuTables[MATERIA_STATE_PANEL].row != 0) {
            goto draw;
        }
        SysMenuDrawWindow(&g_MateriaWindows[4]);
        break;
    }
    if (SysMenuGetMenuListState() != 0) {
        return;
    }
    if (SysMenuIsWindowActive()) {
        return;
    }
    switch (g_MateriaState) {
    case MATERIA_STATE_PANEL:
    case MATERIA_STATE_SLOT:
    case MATERIA_STATE_ARRANGE:
        if (g_Pad0KeysRepeat & PAD_L1) {
            do {
                g_MateriaPartySlot--;
                if (g_MateriaPartySlot < 0) {
                    g_MateriaPartySlot = 2;
                }
            } while (Savemap.partyID[g_MateriaPartySlot] == CHAR_EMPTY);
        } else if (g_Pad0KeysRepeat & PAD_R1) {
            do {
                g_MateriaPartySlot++;
                if (g_MateriaPartySlot >= 3) {
                    g_MateriaPartySlot = 0;
                }
            } while (Savemap.partyID[g_MateriaPartySlot] == CHAR_EMPTY);
        }
        break;
    }
    switch (g_MateriaState) {
    case MATERIA_STATE_SLOT:
        column = g_MateriaMenuTables[MATERIA_STATE_SLOT].column;
        SysMenuHandleButtons(&g_MateriaMenuTables[MATERIA_STATE_SLOT]);
        break;
    case MATERIA_STATE_COMMAND:
        column = g_MateriaMenuTables[MATERIA_STATE_COMMAND].column;
        row = g_MateriaMenuTables[MATERIA_STATE_COMMAND].row;
        SysMenuHandleButtons(&g_MateriaMenuTables[MATERIA_STATE_COMMAND]);
        dx = g_MateriaMenuTables[MATERIA_STATE_COMMAND].column - column;
        dy = g_MateriaMenuTables[MATERIA_STATE_COMMAND].row - row;
        while (1) {
            if (dy == 0 && dx == 0) {
                if (g_MateriaCommands[g_MateriaMenuTables[MATERIA_STATE_COMMAND].row +
                                      g_MateriaMenuTables[MATERIA_STATE_COMMAND].column * 4]
                        .menuOptionFlags == 0) {
                    break;
                }
                g_MateriaMenuTables[MATERIA_STATE_COMMAND].row = 0;
                g_MateriaMenuTables[MATERIA_STATE_COMMAND].column = 0;
            }
            if (g_MateriaCommands[g_MateriaMenuTables[MATERIA_STATE_COMMAND].row +
                                  g_MateriaMenuTables[MATERIA_STATE_COMMAND].column * 4]
                    .menuOptionFlags == 0) {
                break;
            }
            g_MateriaMenuTables[MATERIA_STATE_COMMAND].row += dy;
            g_MateriaMenuTables[MATERIA_STATE_COMMAND].column += dx;
            g_MateriaMenuTables[MATERIA_STATE_COMMAND].row &= 3;
            g_MateriaMenuTables[MATERIA_STATE_COMMAND].column %= g_ActiveCharacters[g_MateriaPartySlot].commandColumns;
        }
        break;
    default:
        SysMenuHandleButtons(&g_MateriaMenuTables[g_MateriaState]);
        break;
    }
    switch (g_MateriaState) {
    case MATERIA_STATE_PANEL:
        if ((g_Pad0KeysPressed & PAD_RIGHT) || (g_Pad0KeysPressed & PAD_CROSS)) {
            g_MateriaState = MATERIA_STATE_SLOT;
            g_MateriaMenuTables[MATERIA_STATE_SLOT].row = g_MateriaMenuTables[MATERIA_STATE_PANEL].row;
        } else if (g_Pad0KeysPressed & PAD_CIRCLE) {
            if (g_MateriaMenuTables[MATERIA_STATE_PANEL].row == 0) {
                MateriaPlaySfx(SFX_MENU_CURSOR_MOVE);
                g_MateriaState = MATERIA_STATE_COMMAND;
                SysMenuSetCursorMovement(&g_MateriaMenuTables[MATERIA_STATE_COMMAND], 0, 0,
                                         g_ActiveCharacters[g_MateriaPartySlot].commandColumns, 4, 0, 0,
                                         g_ActiveCharacters[g_MateriaPartySlot].commandColumns, 4, 0, 0, 1, 1, 0);
            } else if (locked == 0) {
                MateriaPlaySfx(SFX_MENU_CURSOR_MOVE);
                g_MateriaState = MATERIA_STATE_ARRANGE;
                SysMenuSetCursorMovement(&g_MateriaMenuTables[MATERIA_STATE_ARRANGE], 0, 0, 1, 3, 0, 0, 1, 3, 0, 0, 0,
                                         1, 0);
                SysMenuSetCursorMovement(&g_MateriaMenuTables[MATERIA_STATE_DISCARD], 0, 0, 1, 10, 0, 0, 1,
                                         MAX_MATERIA_COUNT, 0, 0, 0, 0, 0);
            } else {
                MateriaPlaySfx(SFX_MENU_BAD);
            }
        }
        break;
    case MATERIA_STATE_SLOT:
        if ((g_Pad0KeysPressed & PAD_LEFT) && column == g_MateriaMenuTables[MATERIA_STATE_SLOT].column && column == 0) {
            g_MateriaState = MATERIA_STATE_PANEL;
            g_MateriaMenuTables[MATERIA_STATE_PANEL].row = g_MateriaMenuTables[MATERIA_STATE_SLOT].row;
        } else if (g_Pad0KeysPressed & PAD_CIRCLE) {
            switch (g_MateriaMenuTables[MATERIA_STATE_SLOT].row) {
            case MATERIA_SLOTS_WEAPON:
                slots = GetPartySlotWeaponMateriaSlots(g_MateriaPartySlot);
                break;
            case MATERIA_SLOTS_ARMOR:
                slots = GetPartySlotArmorMateriaSlots(g_MateriaPartySlot);
                break;
            }
            if (slots[g_MateriaMenuTables[MATERIA_STATE_SLOT].column] != 0 && locked == 0) {
                MateriaPlaySfx(SFX_MENU_CURSOR_MOVE);
                g_MateriaState = MATERIA_STATE_INVENTORY;
            } else {
                if (locked != 0 && Savemap.partyID[g_MateriaPartySlot] == CHAR_SEPHIROTH) {
                    SysMenuRequestAddWindow(g_MateriaLockedText, TEXT_WHITE);
                }
                MateriaPlaySfx(SFX_MENU_BAD);
            }
        } else if (g_Pad0KeysPressed & PAD_TRIANGLE) {
            switch (g_MateriaMenuTables[MATERIA_STATE_SLOT].row) {
            case MATERIA_SLOTS_WEAPON:
                slots = GetPartySlotWeaponMateriaSlots(g_MateriaPartySlot);
                if (slots[g_MateriaMenuTables[MATERIA_STATE_SLOT].column] != 0 && locked == 0) {
                    s32 m =
                        g_MateriaParty[g_MateriaCharId].materia_weapon[g_MateriaMenuTables[MATERIA_STATE_SLOT].column];
                    if (m != MATERIA_EMPTY) {
                        row = SysMenuAddMateria(m);
                        if (row == -1) {
                            MateriaPlaySfx(SFX_1BF);
                            g_MateriaParty[g_MateriaCharId]
                                .materia_weapon[g_MateriaMenuTables[MATERIA_STATE_SLOT].column] = MATERIA_EMPTY;
                            SysInitPlayerStatFromEquip(g_MateriaPartySlot);
                            SysInitPlayerStatFromMateria((u8)g_MateriaPartySlot);
                            SysCalcTotalLureGilPreempVal();
                            return;
                        }
                    }
                    MateriaPlaySfx(SFX_MENU_BAD);
                } else {
                    if (locked != 0 && Savemap.partyID[g_MateriaPartySlot] == CHAR_SEPHIROTH) {
                        SysMenuRequestAddWindow(g_MateriaLockedText, TEXT_WHITE);
                    }
                    MateriaPlaySfx(SFX_MENU_BAD);
                }
                break;
            case MATERIA_SLOTS_ARMOR:
                slots = GetPartySlotArmorMateriaSlots(g_MateriaPartySlot);
                if (slots[g_MateriaMenuTables[MATERIA_STATE_SLOT].column] != 0 && locked == 0) {
                    s32 m =
                        g_MateriaParty[g_MateriaCharId].materia_armor[g_MateriaMenuTables[MATERIA_STATE_SLOT].column];
                    if (m != MATERIA_EMPTY) {
                        row = SysMenuAddMateria(m);
                        if (row == -1) {
                            MateriaPlaySfx(SFX_1BF);
                            g_MateriaParty[g_MateriaCharId]
                                .materia_armor[g_MateriaMenuTables[MATERIA_STATE_SLOT].column] = MATERIA_EMPTY;
                            SysInitPlayerStatFromEquip(g_MateriaPartySlot);
                            SysInitPlayerStatFromMateria((u8)g_MateriaPartySlot);
                            SysCalcTotalLureGilPreempVal();
                            return;
                        }
                    }
                    MateriaPlaySfx(SFX_MENU_BAD);
                } else {
                    if (locked != 0 && Savemap.partyID[g_MateriaPartySlot] == CHAR_SEPHIROTH) {
                        SysMenuRequestAddWindow(g_MateriaLockedText, TEXT_WHITE);
                    }
                    MateriaPlaySfx(SFX_MENU_BAD);
                }
                break;
            }
        } else if (g_Pad0KeysPressed & PAD_CROSS) {
            MateriaPlaySfx(SFX_MENU_BACK);
            SysMenuSetMenuListAnimation(MENU_LIST_CLOSE, 0);
            SysMenuLoadMenuFileById(MENU_FILE_MAIN);
            MATERIA_Exit();
        } else if (g_Pad0KeysPressed & PAD_SQUARE) {
            MateriaPlaySfx(SFX_MENU_CURSOR_MOVE);
            SysMenuSetMenuListAnimation(MENU_LIST_SWITCH, MENU_FILE_EQUIP);
            SysMenuLoadMenuFileById(MENU_FILE_EQUIP);
            g_MenuPartySlot = g_MateriaPartySlot;
            MATERIA_Exit();
        }
        break;
    case MATERIA_STATE_INVENTORY:
        if (g_MateriaMenuTables[MATERIA_STATE_INVENTORY].scrolling == 0) {
            if (g_Pad0KeysPressed & PAD_CIRCLE) {
                MateriaPlaySfx(SFX_1BF);
                switch (g_MateriaMenuTables[MATERIA_STATE_SLOT].row) {
                case MATERIA_SLOTS_WEAPON:
                    m = g_MateriaParty[g_MateriaCharId].materia_weapon[g_MateriaMenuTables[MATERIA_STATE_SLOT].column];
                    g_MateriaParty[g_MateriaCharId].materia_weapon[g_MateriaMenuTables[MATERIA_STATE_SLOT].column] =
                        Savemap.materia[g_MateriaMenuTables[MATERIA_STATE_INVENTORY].rowOffset +
                                        g_MateriaMenuTables[MATERIA_STATE_INVENTORY].row];
                    g_MateriaState = MATERIA_STATE_SLOT;
                    Savemap.materia[g_MateriaMenuTables[MATERIA_STATE_INVENTORY].rowOffset +
                                    g_MateriaMenuTables[MATERIA_STATE_INVENTORY].row] = m;
                    break;
                case MATERIA_SLOTS_ARMOR:
                    m = g_MateriaParty[g_MateriaCharId].materia_armor[g_MateriaMenuTables[MATERIA_STATE_SLOT].column];
                    g_MateriaParty[g_MateriaCharId].materia_armor[g_MateriaMenuTables[MATERIA_STATE_SLOT].column] =
                        Savemap.materia[g_MateriaMenuTables[MATERIA_STATE_INVENTORY].rowOffset +
                                        g_MateriaMenuTables[MATERIA_STATE_INVENTORY].row];
                    g_MateriaState = MATERIA_STATE_SLOT;
                    Savemap.materia[g_MateriaMenuTables[MATERIA_STATE_INVENTORY].rowOffset +
                                    g_MateriaMenuTables[MATERIA_STATE_INVENTORY].row] = m;
                    break;
                }
                SysInitPlayerStatFromEquip(g_MateriaPartySlot);
                SysInitPlayerStatFromMateria((u8)g_MateriaPartySlot);
                SysCalcTotalLureGilPreempVal();
            } else if (g_Pad0KeysPressed & PAD_CROSS) {
                MateriaPlaySfx(SFX_MENU_BACK);
                g_MateriaState = MATERIA_STATE_SLOT;
            }
        }
        break;
    case MATERIA_STATE_COMMAND:
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            MateriaPlaySfx(SFX_MENU_CURSOR_MOVE);
            switch (g_MateriaCommands[g_MateriaMenuTables[MATERIA_STATE_COMMAND].column * 4 +
                                      g_MateriaMenuTables[MATERIA_STATE_COMMAND].row]
                        .initialCursorAction) {
            case COMMAND_ACTION_MAGIC:
            case COMMAND_ACTION_W_MAGIC:
                MateriaClearSingleTargetAll();
                g_MateriaState = MATERIA_STATE_MAGIC;
                SysMenuSetCursorMovement(&g_MateriaMenuTables[MATERIA_STATE_MAGIC], 0, 0, 3, 3, 0, 0, 3, 18, 0, 0, 2, 0,
                                         0);
                break;
            case COMMAND_ACTION_SUMMON:
            case COMMAND_ACTION_W_SUMMON:
                g_MateriaState = MATERIA_STATE_SUMMON;
                SysMenuSetCursorMovement(&g_MateriaMenuTables[MATERIA_STATE_SUMMON], 0, 0, 2, 3, 0, 0, 2, 8, 0, 0, 2, 0,
                                         0);
                break;
            case COMMAND_ACTION_ENEMY_SKILL:
                g_MateriaState = MATERIA_STATE_ENEMY_SKILL;
                SysMenuSetCursorMovement(&g_MateriaMenuTables[MATERIA_STATE_ENEMY_SKILL], 0, 0, 2, 3, 0, 0, 2, 12, 0, 0,
                                         2, 0, 0);
                break;
            }
        } else if (g_Pad0KeysPressed & PAD_CROSS) {
            MateriaPlaySfx(SFX_MENU_BACK);
            g_MateriaState = MATERIA_STATE_PANEL;
        }
        break;
    case MATERIA_STATE_MAGIC:
        if (g_MateriaMenuTables[MATERIA_STATE_MAGIC].scrolling == 0 && (g_Pad0KeysPressed & PAD_CROSS)) {
            MateriaPlaySfx(SFX_MENU_BACK);
            g_MateriaState = MATERIA_STATE_COMMAND;
        }
        break;
    case MATERIA_STATE_SUMMON:
        if (g_MateriaMenuTables[MATERIA_STATE_SUMMON].scrolling == 0 && (g_Pad0KeysPressed & PAD_CROSS)) {
            MateriaPlaySfx(SFX_MENU_BACK);
            g_MateriaState = MATERIA_STATE_COMMAND;
        }
        break;
    case MATERIA_STATE_ENEMY_SKILL:
        if (g_MateriaMenuTables[MATERIA_STATE_ENEMY_SKILL].scrolling == 0 && (g_Pad0KeysPressed & PAD_CROSS)) {
            MateriaPlaySfx(SFX_MENU_BACK);
            g_MateriaState = MATERIA_STATE_COMMAND;
        }
        break;
    case MATERIA_STATE_ARRANGE:
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            switch (g_MateriaMenuTables[MATERIA_STATE_ARRANGE].row) {
            case 0:
                MateriaPlaySfx(SFX_MENU_CURSOR_MOVE);
                MateriaArrange(0);
                break;
            case 1:
                MateriaPlaySfx(SFX_1BF);
                for (i = 0; i < 8; i++) {
                    m = Savemap.party[g_BattleCharIdToCharId[Savemap.partyID[g_MateriaPartySlot]]].materia_weapon[i];
                    if (m != MATERIA_EMPTY && m != SysMenuAddMateria(m)) {
                        Savemap.party[g_BattleCharIdToCharId[Savemap.partyID[g_MateriaPartySlot]]].materia_weapon[i] =
                            MATERIA_EMPTY;
                    }
                    m = Savemap.party[g_BattleCharIdToCharId[Savemap.partyID[g_MateriaPartySlot]]].materia_armor[i];
                    if (m != MATERIA_EMPTY && m != SysMenuAddMateria(m)) {
                        Savemap.party[g_BattleCharIdToCharId[Savemap.partyID[g_MateriaPartySlot]]].materia_armor[i] =
                            MATERIA_EMPTY;
                    }
                }
                SysInitPlayerStatFromEquip(g_MateriaPartySlot);
                SysInitPlayerStatFromMateria((u8)g_MateriaPartySlot);
                SysCalcTotalLureGilPreempVal();
                break;
            case 2:
                MateriaPlaySfx(SFX_MENU_CURSOR_MOVE);
                g_MateriaState = MATERIA_STATE_DISCARD;
                break;
            }
        } else if (g_Pad0KeysPressed & PAD_CROSS) {
            MateriaPlaySfx(SFX_MENU_BACK);
            g_MateriaState = MATERIA_STATE_PANEL;
        }
        break;
    case MATERIA_STATE_DISCARD:
        if (g_MateriaMenuTables[MATERIA_STATE_DISCARD].scrolling == 0) {
            if (g_Pad0KeysPressed & PAD_CIRCLE) {
                if (Savemap.materia[CURSOR_ROW(g_MateriaMenuTables[MATERIA_STATE_DISCARD])] != MATERIA_EMPTY) {
                    MateriaPlaySfx(SFX_MENU_CURSOR_MOVE);
                    SysMenuSetCursorMovement(&g_MateriaMenuTables[MATERIA_STATE_DISCARD_CONFIRM], 0, 1, 1, 2, 0, 0, 1,
                                             2, 0, 0, 0, 1, 0);
                    g_MateriaState = MATERIA_STATE_DISCARD_CONFIRM;
                } else {
                    MateriaPlaySfx(SFX_MENU_BAD);
                }
            } else if (g_Pad0KeysPressed & PAD_CROSS) {
                MateriaPlaySfx(SFX_MENU_BACK);
                g_MateriaState = MATERIA_STATE_ARRANGE;
            }
        }
        break;
    case MATERIA_STATE_DISCARD_CONFIRM:
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            if (g_MateriaMenuTables[MATERIA_STATE_DISCARD_CONFIRM].row == 0) {
                MateriaPlaySfx(SFX_MENU_CURSOR_MOVE);
                g_MateriaState = MATERIA_STATE_DISCARD;
                Savemap.materia[CURSOR_ROW(g_MateriaMenuTables[MATERIA_STATE_DISCARD])] = MATERIA_EMPTY;
            } else {
                MateriaPlaySfx(SFX_MENU_CURSOR_MOVE);
            }
            g_MateriaState = MATERIA_STATE_DISCARD;
        } else if (g_Pad0KeysPressed & PAD_CROSS) {
            MateriaPlaySfx(SFX_MENU_BACK);
            g_MateriaState = MATERIA_STATE_DISCARD;
        }
        break;
    }
}

void MATERIA_Exit(void) { g_EquipMenuOpen = 0; }

static void MateriaIdle(void) {}

// Moves the model with the second controller and turns it.
static void MateriaModelControl(void) {
    if (g_Pad1Keys & PAD_R1) {
        *g_MateriaModelZ -= 128;
    }
    if (g_Pad1Keys & PAD_R2) {
        *g_MateriaModelZ += 128;
    }
    *g_MateriaModelAngle += 32;
}

// Takes the first triangle of a TMD model and makes a textured primitive of it
// for each frame buffer.
static void MateriaModelLoad(u_long* tmd, MateriaModel* model) {
    TMD_PRIM prim;
    s32 unused[2];
    s32 n;
    s32 i;
    MateriaModelFace* face;
    POLY_FT3* poly;
    POLY_FT3* poly2;

    face = model->faces;
    poly = model->polys[0];
    poly2 = model->polys[1];
    n = OpenTMD(tmd, 0);
    if (n >= 2) {
        n = 1;
    }
    for (i = 0; i < n; i++, face++, poly++, poly2++) {
        if (ReadTMD(&prim) == 0) {
            break;
        }
        SetPolyFT3(poly);
        SetShadeTex(poly, 1);
        face->normals[0].vx = prim.n0.vx;
        face->normals[0].vy = prim.n0.vy;
        face->normals[0].vz = prim.n0.vz;
        face->normals[1].vx = prim.n1.vx;
        face->normals[1].vy = prim.n1.vy;
        face->normals[1].vz = prim.n1.vz;
        face->normals[2].vx = prim.n2.vx;
        face->normals[2].vy = prim.n2.vy;
        face->normals[2].vz = prim.n2.vz;
        face->vertices[0].vx = prim.x0.vx;
        face->vertices[0].vy = prim.x0.vy;
        face->vertices[0].vz = prim.x0.vz;
        face->vertices[1].vx = prim.x1.vx;
        face->vertices[1].vy = prim.x1.vy;
        face->vertices[1].vz = prim.x1.vz;
        face->vertices[2].vx = prim.x2.vx;
        face->vertices[2].vy = prim.x2.vy;
        face->vertices[2].vz = prim.x2.vz;
        poly->clut = GetClut(0, 510);
        poly->tpage = GetTPage(1, 1, 832, 0);
        *poly2 = *poly;
    }
    model->count = i;
}

static void MateriaModelInit() {}

static void MateriaModelDummy1(void) {}

static void MateriaModelDummy2(void) {}

static void MateriaModelDummy3(void) {}

static void MateriaModelDummy4(void) {}
