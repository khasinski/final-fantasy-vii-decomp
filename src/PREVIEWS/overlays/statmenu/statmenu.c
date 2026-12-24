//! PSYQ=3.3 CC1=2.7.2
#include "menu/menu.h"

#define NUM_BASE_STATS 6
#define NUM_ELEMENTS 9 // shown by the menu
#define NUM_STATUSES 27
#define STATUS_UNUSED 19 // STATUS_DUAL, which has no name in the menu

// Linker-defined overlay scratch polygon buffer (shares unused overlay RAM).
#ifdef STAT_SEPARATE_PAGES
#ifdef STAT_POLYS_FOR_IMMUNITIES
extern u8 g_StatStatusPolys[2][0x2000];
#else
extern u8 g_StatStatusPolys[2][0x4000];
#endif
#else
#ifndef STAT_DIGITS
#define STAT_VALUE_X 88
#define STAT_DIGITS 3
#endif
#define STAT_LABEL_Y 0
#define LIMIT_LEVEL_X 212
#define DrawStatLabel SysMenuDraw8widthFont
#endif
s32 g_StatPage = -1; // 0: stats and equipment, 1: elements/statuses (or elements only in localized), 2: statuses (localized)
#ifdef STAT_SEPARATE_PAGES
#include "../../../retail/statmenu/labels.inc"
#else
u8 g_StatElementLabels[10][10] = {
    _S("ぞくせい"), _S("ついか"),       _S("こうげき"), _S("ぼうぎょ"), _S("はんげん"),
    _S("むこう"),   _S("きゅうしゅう"), _S(""),         _S(""),         _S(""),
};
u8 g_StatLabels[NUM_BASE_STATS][10] = {
    _S("ちから"), _S("すばやさ"), _S("たいりょく"), _S("まりょく"), _S("せいしん"), _S("うん"),
};
// 7-9: weapon, armor, accessory
u8 g_StatDerivedLabels[10][10] = {
    _S("こうげきりょく"), _S("めいちゅうりつ"),   _S("ぼうぎょりょく"), _S("かいひりつ"), _S("まほうこうげき"),
    _S("まほうぼうぎょ"), _S("まほうかいひりつ"), _S("ぶ　き："),       _S("ぼうぐ："),   _S("アクセサリ："),
};
u8 g_StatLimitLevelLabels[9][10] = {
    _S("リミットレベル"), {255}, {255}, {255}, {255}, {255}, {255}, {255}, {255},
};
#endif
MenuRect g_StatWindow[1] = {
    {0, 5, 364, 219},
};
s16 g_CommandWindowWidths[4] = {60, 104, 152, 192}; // by number of command columns
MenuRect g_CommandWindow[8] = {
    {0, 0, 0, 56},
    {0, 0, 251, 56},
    {0, 0, 69, 56},
};
LimitGaugeColor g_LimitGaugeColors[8] = {
    {0, 0, 128}, {128, 0, 128}, {128, 0, 0}, {128, 64, 0}, {128, 128, 0}, {64, 128, 0}, {0, 128, 0}, {0, 128, 128},
};
MenuTable g_StatMenuTables[3];
s32 g_StatPartySlot; // party slot on display

static void PlaySfx(u16 id) {
    g_AkaoCmd.opcode = AKAO_PLAY_MENU_SOUND;
    g_AkaoCmd.params[0] = id;
    g_AkaoCmd.params[1] = id;
    AkaoExec();
}

void STATMENU_Init(void) {
    s32 unused[2];

    SysMenuSetCursorMovement(&g_StatMenuTables[0], 0, 0, 1, 3, 0, 0, 1, 3, 0, 0, 0, 1, 0);
    SysMenuSetCursorMovement(&g_StatMenuTables[1], 0, 0, 1, 3, 0, 0, 1, 9, 0, 0, 0, 0, 0);
    g_StatPage = 0;
    g_StatPartySlot = g_MenuPartySlot;
}

static void DrawCharacterHeader(void) {
    RECT rect;

    SysMenuDrawPartyStatus(62, 14, g_StatPartySlot);
    SysMenuDrawAvatar(10, 9, 48, 48, 0, PARTY_PORTRAIT_V(g_StatPartySlot), 48, 48, PARTY_PORTRAIT_CLUT(g_StatPartySlot), 0);
    setRECT(&rect, 0, 0, 256, 256);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(3), &rect);
}

// The status names as single letters, 13 to a line, the ones that apply lit up.
// Row 0 is what the character's attack inflicts, row 1 what the character is immune to.
static void DrawStatusRow(s32 x, s32 y, s32 row) {
    s32 i;
    s32 active;
    u8* letters; // two bytes each, elements first, then statuses
    s32 letterX;
    s32 letterY;
    s32 unused[4];

    for (i = 0; i < NUM_STATUSES; i++) {
        if (i == STATUS_UNUSED) {
            continue;
        }
        letters = SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_ELEMENTS, KERNEL_NAME);
        switch (row) {
        case 0:
            active = g_ActiveCharacters[g_StatPartySlot].physicalAttackStatuses & (1 << i);
            break;
        case 1:
            active = g_ActiveCharacters[g_StatPartySlot].immuneStatuses & (1 << i);
            break;
        }
        if (i != 26) {
            letterX = x + ((i % 13) * 14 + 106);
            if (i >= 20) {
                letterX -= 14;
            }
            letterY = y + row * 32;
            if (i / 13) {
                letterY += 16;
            }
            SysMenuDrawSingleLetter(letterX, letterY, active ? 7 : 0,
                                    (letters[(NUM_ELEMENTS + i) * 2 + 1] << 8) | letters[(NUM_ELEMENTS + i) * 2]);
        } else {
            SysMenuDrawSingleLetter(x + 274, y + row * 32 + 16, active ? 7 : 0,
                                    (letters[(NUM_ELEMENTS + 26) * 2 + 1] << 8) | letters[(NUM_ELEMENTS + 26) * 2]);
        }
    }
}

// Same for the elements: 0 attack, 1 halved, 2 nullified, 3 absorbed.
static void DrawElementRow(s32 x, s32 y, s32 row) {
    s32 i;
    s32 active;
    u8* letters;
    s32 unused[4];

    for (i = 0; i < NUM_ELEMENTS; i++) {
        letters = SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_ELEMENTS, KERNEL_NAME);
        switch (row) {
        case 0:
            active = g_ActiveCharacters[g_StatPartySlot].physicalAttackElements & (1 << i);
            break;
        case 1:
            active = g_ActiveCharacters[g_StatPartySlot].halvedElements & (1 << i);
            break;
        case 2:
            active = g_ActiveCharacters[g_StatPartySlot].nullifiedElements & (1 << i);
            break;
        case 3:
            active = g_ActiveCharacters[g_StatPartySlot].absorbedElements & (1 << i);
            break;
        }
        SysMenuDrawSingleLetter(x + 106 + i * 14, y + row * 16, active ? 7 : 0,
                                (letters[i * 2 + 1] << 8) | letters[i * 2]);
    }
}

#ifdef STAT_SEPARATE_PAGES
#include "../../../retail/statmenu/element_page.inc"
#else
static void DrawElementPage(s32 x, s32 y) {
    s32 unused[2];
    RECT rect;
    RECT* r;

    DrawElementRow(x, y, 0);
    DrawElementRow(x, y, 1);
    DrawElementRow(x, y, 2);
    DrawElementRow(x, y, 3);
    DrawStatusRow(x, y + 68, 0);
    DrawStatusRow(x, y + 68, 1);
    r = &rect;
    setRECT(r, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, 0x3E, r);
    SysMenuDraw8widthFont(x, y + 4, g_StatElementLabels[0], TEXT_CYAN);
    SysMenuDraw8widthFont(x + 48, y + 4, g_StatElementLabels[2], TEXT_CYAN);
    SysMenuDraw8widthFont(x + 48, y + 20, g_StatElementLabels[4], TEXT_CYAN);
    SysMenuDraw8widthFont(x + 48, y + 36, g_StatElementLabels[5], TEXT_CYAN);
    SysMenuDraw8widthFont(x + 48, y + 52, g_StatElementLabels[6], TEXT_CYAN);
    SysMenuDraw8widthFont(x, y + 72, g_StatElementLabels[1], TEXT_CYAN);
    SysMenuDraw8widthFont(x + 48, y + 72, g_StatElementLabels[2], TEXT_CYAN);
    SysMenuDraw8widthFont(x + 48, y + 104, g_StatElementLabels[3], TEXT_CYAN);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(1), r);
}
#endif

// The slots of a weapon or an armor with the materia in them. See ArmorRecord for the slot kinds:
// 3 and 7 are the right half of a linked pair, 5 and up let the materia grow.
static void DrawMateriaSlots(s32 x, s32 y, u8* slots, Materia* materia) {
    RECT rect;
    s32 i;

    for (i = 0; i < NUM_MATERIA_ROW; i++) {
        if (slots[i] != SLOT_NONE && (slots[i] == SLOT_LINK_RIGHT || slots[i] == SLOT_GROWTH_LINK_RIGHT)) {
            SysMenuDrawTexturedRect(x + i * 16 - 8, y, 0x70, 0x30, 16, 16, 1, 0);
        }
    }
    for (i = 0; i < NUM_MATERIA_ROW; i++) {
        if (slots[i] != SLOT_NONE) {
            if (materia[i].materiaId != MATERIA_NONE) {
                SysMenuDrawTexturedRect(x + i * 16, y, 0x80, 0x20, 16, 16,
                                        SysMenuGetMateriaColor(materia[i].materiaId), 1);
            }
            if (slots[i] >= SLOT_GROWTH) {
                SysMenuDrawTexturedRect(x + i * 16, y, 0x80, 0x30, 16, 16, 1, 0);
            } else {
                SysMenuDrawTexturedRect(x + i * 16, y, 0x70, 0x20, 16, 16, 1, 0);
            }
        }
    }
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(1), NULL);
    rect.x = x - 2;
    rect.w = 128;
    rect.y = y;
    rect.h = 11;
    SysMenuDrawScrollbarTrack(&rect);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(0), NULL);
}

static void DrawEquipment(s32 x, s32 y) {
    SavePartyMember* chr;
    SavePartyMember* party = Savemap.party;

    chr = &party[g_BattleCharIdToCharId[Savemap.partyID[g_StatPartySlot]]];
    SysMenuDrawString(x + 56, y, SysGetItemName(chr->weapon + INV_TYPE_WEAPON_START), TEXT_WHITE);
    SysMenuDrawString(x + 56, y + 32, SysGetItemName(chr->armor | INV_TYPE_ARMOR_START), TEXT_WHITE);
    if (chr->accessory != ACCESSORY_NONE) {
        SysMenuDrawString(x + 56, y + 64, SysGetItemName(chr->accessory + INV_TYPE_ACCESSORY_START), TEXT_WHITE);
    }
#ifdef STAT_SEPARATE_PAGES
    SysMenuDrawString(x + 16, y, g_StatDerivedLabels[7], TEXT_CYAN);
    SysMenuDrawString(x + 16, y + 32, g_StatDerivedLabels[8], TEXT_CYAN);
    SysMenuDrawString(x + 16, y + 64, g_StatDerivedLabels[9], TEXT_CYAN);
#else
    SysMenuDraw8widthFont(x + 16, y + 3, g_StatDerivedLabels[7], TEXT_CYAN);
    SysMenuDraw8widthFont(x + 16, y + 35, g_StatDerivedLabels[8], TEXT_CYAN);
    SysMenuDraw8widthFont(x, y + 67, g_StatDerivedLabels[9], TEXT_CYAN);
#endif
    DrawMateriaSlots(x + 48, y + 16, g_WeaponTable[chr->weapon].materiaSlot, (Materia*)chr->materia_weapon);
    DrawMateriaSlots(x + 48, y + 48, g_ArmorTable[chr->armor].materiaSlot, (Materia*)chr->materia_armor);
}

static void DrawStats(s32 x, s32 y) {
    RECT rect;
    s32 i;
    s32 chr;
    s32 attack, attackPercent, defense, defensePercent, magicAttack, magicDefense, magicDefensePercent;

    chr = Savemap.partyID[g_StatPartySlot];
    for (i = 0; i < NUM_BASE_STATS; i++) {
        DrawStatLabel(x, y + i * 12 + STAT_LABEL_Y, g_StatLabels[i], 5);
    }
    SysMenuDrawDigitsWithoutLeadingZeroes(x + STAT_VALUE_X, y, g_ActiveCharacters[g_StatPartySlot].strength,
                                          STAT_DIGITS, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + STAT_VALUE_X, y + 12, g_ActiveCharacters[g_StatPartySlot].dexterity,
                                          STAT_DIGITS, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + STAT_VALUE_X, y + 24, g_ActiveCharacters[g_StatPartySlot].vitality,
                                          STAT_DIGITS, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + STAT_VALUE_X, y + 36, g_ActiveCharacters[g_StatPartySlot].magic,
                                          STAT_DIGITS, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + STAT_VALUE_X, y + 48, g_ActiveCharacters[g_StatPartySlot].spirit,
                                          STAT_DIGITS, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + STAT_VALUE_X, y + 60, g_ActiveCharacters[g_StatPartySlot].luck,
                                          STAT_DIGITS, TEXT_WHITE);
#ifdef STAT_SEPARATE_PAGES
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(1), &rect);
#endif
    y += 77;
    for (i = 0; i < 7; i++) {
        DrawStatLabel(x, y + i * 12 + STAT_LABEL_Y, g_StatDerivedLabels[i], 5);
    }
    attack = g_ActiveCharacters[g_StatPartySlot].physAttack;
    attackPercent = g_WeaponTable[Savemap.party[g_BattleCharIdToCharId[chr]].weapon].attackPercent;
    defense = g_ActiveCharacters[g_StatPartySlot].physDefence;
    defensePercent = (g_ActiveCharacters[g_StatPartySlot].dexterity >> 2) +
                     g_ArmorTable[Savemap.party[g_BattleCharIdToCharId[chr]].armor].defensePercent;
    magicAttack = g_ActiveCharacters[g_StatPartySlot].magAttack;
    magicDefense = g_ActiveCharacters[g_StatPartySlot].magDefence;
    magicDefensePercent = g_ArmorTable[Savemap.party[g_BattleCharIdToCharId[chr]].armor].magicDefensePercent;
    SysMenuDrawDigitsWithoutLeadingZeroes(x + STAT_VALUE_X, y, attack, STAT_DIGITS, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + STAT_VALUE_X, y + 12, attackPercent, STAT_DIGITS, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + STAT_VALUE_X, y + 24, defense, STAT_DIGITS, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + STAT_VALUE_X, y + 36, defensePercent, STAT_DIGITS, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + STAT_VALUE_X, y + 48, magicAttack, STAT_DIGITS, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + STAT_VALUE_X, y + 60, magicDefense, STAT_DIGITS, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(x + STAT_VALUE_X, y + 72, magicDefensePercent, STAT_DIGITS, TEXT_WHITE);
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(1), &rect);
}

// Experience and limit gauges. The limit gauge shows Sadness and Fury in their colour and
// runs through all of them when full.
static void DrawLimitAndExp(s32 frame) {
    RECT rect;
    s32 id;
    s32 r, g, b;
    s32 k;

    id = g_BattleCharIdToCharId[Savemap.partyID[g_StatPartySlot]];
    k = id;
    if (Savemap.party[id].limit_charge == LIMIT_GAUGE_FULL) {
        r = g_LimitGaugeColors[(frame >> 1) & 7].r;
        g = g_LimitGaugeColors[(frame >> 1) & 7].g;
        b = g_LimitGaugeColors[(frame >> 1) & 7].b;
    } else if (Savemap.party[id].status_flags & STATUS_SADNESS) {
        r = g_LimitGaugeColors[LIMIT_COLOR_SADNESS].r;
        g = g_LimitGaugeColors[LIMIT_COLOR_SADNESS].g;
        b = g_LimitGaugeColors[LIMIT_COLOR_SADNESS].b;
    } else if (Savemap.party[id].status_flags & STATUS_FURY) {
        r = g_LimitGaugeColors[LIMIT_COLOR_FURY].r;
        g = g_LimitGaugeColors[LIMIT_COLOR_FURY].g;
        b = g_LimitGaugeColors[LIMIT_COLOR_FURY].b;
    } else {
        r = 128;
        g = 32;
        b = 80;
    }
    SysMenuDrawProgressBar(253, 51, Savemap.party[k].limit_charge * LEVEL_BAR_WIDTH / 256, 6, r, g, b);
    SysMenuDrawString(148, 11, SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_LIMIT, KERNEL_NAME), TEXT_WHITE);
#ifdef STAT_SEPARATE_PAGES
    SysMenuDrawString(148, 36, SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_NEXT_LEVEL, KERNEL_NAME), TEXT_WHITE);
    SysMenuDrawString(148, 48, g_StatLimitLevelLabels[0], TEXT_WHITE);
#endif
    SysMenuDrawProgressBar(206, 27, Savemap.party[id].level_progress_bar, 6, 128, 32, 32);
    SysMenuDrawTexturedRect(205, 26, 0x88, 8, 64, 8, 7, 0);
    SysMenuDrawTexturedRect(266, 13, 0xF8, 8, 8, 8, 7, 0);
    SysMenuDrawTexturedRect(306, 38, 0xF8, 8, 8, 8, 7, 0);
    SysMenuDrawDigitsWithoutLeadingZeroes(196, 13, Savemap.party[id].exp, 10, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(236, 38, Savemap.party[id].exp_to_next_level, 10, TEXT_WHITE);
#ifndef STAT_SEPARATE_PAGES
    SysMenuDraw8widthFont(148, 38, SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_NEXT_LEVEL, KERNEL_NAME), TEXT_WHITE);
    SysMenuDraw8widthFont(148, 50, g_StatLimitLevelLabels[0], TEXT_WHITE);
#endif
    SysMenuDrawDigitsWithoutLeadingZeroes(LIMIT_LEVEL_X, 50, Savemap.party[id].limit_level, 1, TEXT_WHITE);
    SysMenuDrawTexturedRect(252, 50, 0x88, 8, 64, 8, 7, 0);
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(1), &rect);
}

// Battle command window, as wide as the command materia make it.
static void DrawCommands(s32 x, s32 y) {
    RECT rect;
    MenuRect win;
    ActiveCharacterData* chr;
    s32 columns;
    s32 i;
    s32 j;
    s32 indent;
    s32 single;
    s32 offset;
    s32 columnX;
    s32 mask;
    s32 zero;
    s32 id;

    chr = &g_ActiveCharacters[g_StatPartySlot];
    columns = chr->commandColumns;
    for (i = 0; i < columns; i++) {
        single = columns < 2;
        offset = i * 44 + 6;
        zero = 0;
        j = 0;
        mask = -(i > 0);
        columnX = x + offset;
        for (; j < 4; j++) {
            id = chr->commandMenu[j + i * 4].id;
            if (id != 0xFF) {
                indent = zero;
                if (!single) {
                    indent = mask & 8;
                }
#ifdef STAT_SEPARATE_PAGES
                SysMenuDrawString(columnX + indent, y + j * 12 + 5,
                                  SysKernGetString(KERNEL_TEXT_COMMAND, id, KERNEL_NAME), TEXT_WHITE);
#else
                SysMenuDraw8widthFont(columnX + indent, y + j * 12 + 7,
                                      SysKernGetString(KERNEL_TEXT_COMMAND, id, KERNEL_NAME), TEXT_WHITE);
#endif
            }
        }
    }
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(3), &rect);
    SysMenuSetWindowRect(&win, x, y, g_CommandWindowWidths[columns - 1], g_CommandWindow[0].h);
    SysMenuDrawWindow(&win);
}

// Circle turns the page, L1 and R1 go to the previous or next party member, Cross leaves.
void STATMENU_Main(s32 frame) {
    s32 unused[2];
    RECT rect;
    s32 i;

    SysMenuDrawMenuList(g_MenuRenderBufferIndex);
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(3), &rect);
#if defined(STAT_SEPARATE_PAGES) && !defined(STAT_POLYS_FOR_IMMUNITIES)
    SysMenuSavePoly();
    SysMenuSetPoly(g_StatStatusPolys[g_MenuRenderBufferIndex]);
#endif
    DrawCharacterHeader();
    switch (g_StatPage) {
    case 0:
        DrawCommands(178, 69);
#ifdef STAT_SEPARATE_PAGES
        DrawEquipment(170, 141);
#else
        DrawEquipment(170, 139);
#endif
        DrawStats(36, 61);
        DrawLimitAndExp(frame);
        break;
    case 1:
#ifdef STAT_SEPARATE_PAGES
    case 2:
        DrawElementPage(38, 77);
#else
        DrawElementPage(38, 73);
#endif
        DrawLimitAndExp(frame);
        break;
    }
#if defined(STAT_SEPARATE_PAGES) && !defined(STAT_POLYS_FOR_IMMUNITIES)
    SysMenuRestorePoly();
#endif
    for (i = 0; i < LEN(g_StatWindow); i++) {
        SysMenuDrawWindow(&g_StatWindow[i]);
    }
    if (SysMenuGetMenuListState() != MENU_LIST_CLOSED) {
        return;
    }
    switch (g_StatPage) {
    case 0:
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            PlaySfx(SFX_MENU_CURSOR_MOVE);
            g_StatPage = 1;
        } else if (g_Pad0KeysRepeat & PAD_CROSS) {
            PlaySfx(SFX_MENU_BACK);
            SysMenuSetMenuListAnimation(MENU_LIST_CLOSE, 0);
            SysMenuLoadMenuFileById(MENU_FILE_MAIN);
        }
        break;
    case 1:
#ifdef STAT_SEPARATE_PAGES
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            PlaySfx(SFX_MENU_CURSOR_MOVE);
            g_StatPage = 2;
        } else if (g_Pad0KeysRepeat & PAD_CROSS) {
            PlaySfx(SFX_MENU_BACK);
            SysMenuSetMenuListAnimation(MENU_LIST_CLOSE, 0);
            SysMenuLoadMenuFileById(MENU_FILE_MAIN);
        }
        break;
    case 2:
#endif
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            PlaySfx(SFX_MENU_CURSOR_MOVE);
            g_StatPage = 0;
        } else if (g_Pad0KeysRepeat & PAD_CROSS) {
            PlaySfx(SFX_MENU_BACK);
            SysMenuSetMenuListAnimation(MENU_LIST_CLOSE, 0);
            SysMenuLoadMenuFileById(MENU_FILE_MAIN);
        }
        break;
    }
    if (g_Pad0KeysRepeat & PAD_L1) {
        PlaySfx(SFX_MENU_CURSOR_MOVE);
        do {
            if (--g_StatPartySlot < 0) {
                g_StatPartySlot = NUM_PARTY - 1;
            }
        } while (Savemap.partyID[g_StatPartySlot] == CHAR_EMPTY);
    } else if (g_Pad0KeysRepeat & PAD_R1) {
        PlaySfx(SFX_MENU_CURSOR_MOVE);
        do {
            if (++g_StatPartySlot >= NUM_PARTY) {
                g_StatPartySlot = 0;
            }
        } while (Savemap.partyID[g_StatPartySlot] == CHAR_EMPTY);
    }
}

void STATMENU_Exit(void) {}
