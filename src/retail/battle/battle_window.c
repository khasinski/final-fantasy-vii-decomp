//! PSYQ=3.3 CC1=2.7.2 COMM=true
// The windows of the battle menu in the translated releases: items and summons are lists of one column.
#include "battle/battle_private.h"

// Translated texts need wider columns.
#if defined(RETAIL_PAL_DE)
#define STATUS_NAME_SIZE 14
#define HANDICAP_NAME_SIZE 31
#elif defined(RETAIL_PAL_FR)
#define STATUS_NAME_SIZE 20
#define HANDICAP_NAME_SIZE 32
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define STATUS_NAME_SIZE 12
#define HANDICAP_NAME_SIZE 39
#elif defined(RETAIL_JP_INT)
#define STATUS_NAME_SIZE 12
#define HANDICAP_NAME_SIZE 17
#else
#define STATUS_NAME_SIZE 10
#define HANDICAP_NAME_SIZE 32
#endif

#if defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define COIN_LABEL_X 16
#else
#define COIN_LABEL_X 32
#endif

#if defined(RETAIL_PAL_DE)
#define OTHER_PARTY_PROMPT_SIZE 35
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define OTHER_PARTY_PROMPT_SIZE 36
#else
#define OTHER_PARTY_PROMPT_SIZE 34
#endif

#if defined(RETAIL_PAL_DE)
#define HANDICAP_TEXT_SIZE 26
#elif defined(RETAIL_PAL_FR)
#define HANDICAP_TEXT_SIZE 36
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define HANDICAP_TEXT_SIZE 27
#else
#define HANDICAP_TEXT_SIZE 22
#endif

#ifdef RETAIL_PAL_DE
#define COIN_VALUE_X 92
#define COIN_BACKGROUND_WIDTH 178
#else
#define COIN_VALUE_X 82
#define COIN_BACKGROUND_WIDTH 158
#endif

// The columns of the window with the condition of the party
#ifdef RETAIL_JP_INT
#define TARGET_STATUS_X 91
#define TARGET_CONDITION_X 80
#define TARGET_CONDITION_TITLE_X 80
#else
#define TARGET_STATUS_X 123
#define TARGET_CONDITION_X 102
#define TARGET_CONDITION_TITLE_X 98
#endif

extern u8 g_BattleLongStatusNames[][STATUS_NAME_SIZE];
// The points, "Slot start!" and two titles
extern u8 g_HandicapTexts[][HANDICAP_TEXT_SIZE];
extern u8 g_HandicapLongNames[][HANDICAP_NAME_SIZE];

// The question of the prompt, "yes" and "no"
extern u8 g_OtherPartyPromptTexts[][OTHER_PARTY_PROMPT_SIZE];

s32 BattleOtherPartyPromptAnswerWidth(void);
#define STATUS_UNNAMED                                                                                                 \
    (STATUS_DEATH | STATUS_NEAR_DEATH | STATUS_FROG | STATUS_SMALL | STATUS_SLOW_NUMB | STATUS_BARRIER |               \
     STATUS_M_BARRIER | STATUS_D_SENTENCE | STATUS_MANIPULATE)
#define NUM_NAMED_STATUSES 27
#define HANDICAP_SYMBOL(round, row)                                                                                    \
    g_HandicapReels[(round) * 3 + BattleAbsS32(((row) - g_HandicapReelPositions[round] / 8) % 3)]

void BattleMenuDrawItemIcon(/* s16 x, s16 y, s32 itemId, s32 semiTrans */);
void BattleMenuDrawPartyHpMpBars(s16 slot);

void BattleMenuDrawStatusName(s32 y, s32 status) { SysMenuDraw8widthFont(176, y, g_BattleLongStatusNames[status], 3); }

// The bottom strip: names, Barrier gauges, HP and MP, Limit and time gauges. A list that covers it hides
// it, and Square brings it out again.
void BattleMenuDrawStatus(void) {
    RECT texWindow;
    s16 i;
    s16 k;
    s16 alive;
    s32 x;
    s32 letter;
    u8 r, g, b;
    ActiveCharacterData* units = g_ActiveCharacters;
    s32* masks = g_BattlePartyShownStatusMasks;
    s32* shown = g_BattleShownStatus;
    s32 bit;
    s32 bit2;

    if (g_BattleTimeStopped) {
        SysMenuDrawTexturedRect(279, 3, 96, 8, 24, 5, 1, 0);
    } else {
        SysMenuDrawTexturedRect(279, 3, 112, 0, 24, 5, 1, 0);
    }
    SysMenuDrawTexturedRect(14, 3, 128, 16, 26, 5, 1, 0);
    SysMenuDrawTexturedRect(144, 3, 80, 0, 16, 5, 1, 0);
    SysMenuDrawTexturedRect(210, 3, 96, 0, 16, 5, 1, 0);
    SysMenuDrawTexturedRect(240, 3, 56, 0, 24, 5, 1, 0);
    SysMenuDrawTexturedRect(93, 3, 56, 8, 38, 5, 1, 0);
    if ((BattleMenuWidgetGetState(WIDGET_ITEM) == WIDGET_STATE_OPEN ||
         BattleMenuWidgetGetState(WIDGET_MAGIC) == WIDGET_STATE_OPEN ||
         BattleMenuWidgetGetState(WIDGET_ENEMY_SKILL) == WIDGET_STATE_OPEN ||
         BattleMenuWidgetGetState(WIDGET_SUMMON) == WIDGET_STATE_OPEN ||
         BattleMenuWidgetGetState(WIDGET_TIFA_SLOTS) == WIDGET_STATE_OPEN ||
         BattleMenuWidgetGetState(WIDGET_CAIT_SITH_SLOTS) == WIDGET_STATE_OPEN) &&
        !(g_Pad0Keys & PAD_SQUARE)) {
        return;
    }
    SysMenuSetDrawMode(0, 1, 0x5F, NULL);
    for (i = 0; i < NUM_PARTY; i++) {
        if (Savemap.partyID[i] == CHAR_EMPTY) {
            continue;
        }
        // the names of the statuses take turns
        masks[i] &= ~STATUS_UNNAMED;
        if (!(g_BattleMenuFrameCount & 0xF) || (bit2 = masks[i] & (1 << shown[i])) == 0) {
            if (masks[i] != 0) {
                do {
                    shown[i] = (shown[i] + 1) % NUM_NAMED_STATUSES;
                    bit = 1 << shown[i];
                } while (!(masks[i] & bit));
            }
        }
        alive = !(g_BattleData.actors[i].displayStatus & STATUS_DEATH);
        BattleMenuDrawPartyHpMpBars(i);
        SysMenuSetDrawMode(0, 1, 0x5F, NULL);
        SysMenuDebugMark(8);
        if (g_ActiveCharacters[i].hp == 7777) {
            // lucky sevens
            x = 14;
            for (k = 0; k < 13; k++) {
                letter = Savemap.party[g_BattleCharIdToCharId[Savemap.partyID[i]]].name[k];
                if (letter == CHAR_END) {
                    break;
                }
                x = SysMenuDrawSingleLetter(x, i * 16 + 8, ((g_BattleMenuFrameCount >> 3) - k) & 7, letter);
            }
            setRECT(&texWindow, 0, 0, 255, 255);
            SetDrawMode(g_PolyPtr.dr_mode, 0, 1, 0x3E, &texWindow);
            AddPrim(g_CurrentOT, g_PolyPtr.dr_mode++);
        } else if (BattleMenuWidgetGetState(WIDGET_COMMAND) == WIDGET_STATE_OPEN && g_BattleMenuPartySlot == i &&
                   BattleMenuWidgetGetState(WIDGET_LIMIT) != WIDGET_STATE_OPEN) {
            SysMenuDrawString(14, i * 16 + 8, Savemap.party[g_BattleCharIdToCharId[Savemap.partyID[i]]].name,
                              ((g_BattleMenuFrameCount >> 3) & 1) ? 0 : 7);
        } else {
            SysMenuDrawString(14, i * 16 + 8, Savemap.party[g_BattleCharIdToCharId[Savemap.partyID[i]]].name,
                              alive ? 7 : 2);
        }
        if (units[i].atbTimer == 0xFFFF) {
            if (BattleMenuWidgetGetState(WIDGET_COMMAND) == WIDGET_STATE_OPEN && g_BattleMenuPartySlot == i) {
                SysMenuDrawProgressBar(280, i * 16 + 10, units[i].atbTimer >> 11, 6, g_AtbBarPulseColor,
                                       g_AtbBarPulseColor / 2, 0);
            } else {
                SysMenuDrawProgressBar(280, i * 16 + 10, units[i].atbTimer >> 11, 6, 128, 128, 32);
            }
        } else {
            SysMenuDrawProgressBar(280, i * 16 + 10, units[i].atbTimer >> 11, 6, 16, 128, 64);
        }
        SysMenuDrawTexturedRect(277, i * 16 + 9, 16, 0, 40, 10, 1, 0);
        if ((g_BattleData.limitReadyMask >> i) & 1) {
            r = g_BattleLimitBarColors[(g_BattleMenuFrameCount >> 1) & 7][0];
            g = g_BattleLimitBarColors[(g_BattleMenuFrameCount >> 1) & 7][1];
            b = g_BattleLimitBarColors[(g_BattleMenuFrameCount >> 1) & 7][2];
        } else if (masks[i] & STATUS_SADNESS) {
            r = g_BattleLimitBarColors[0][0];
            g = g_BattleLimitBarColors[0][1];
            b = g_BattleLimitBarColors[0][2];
        } else if (masks[i] & STATUS_FURY) {
            r = g_BattleLimitBarColors[2][0];
            g = g_BattleLimitBarColors[2][1];
            b = g_BattleLimitBarColors[2][2];
        } else {
            r = 128;
            g = 32;
            b = 80;
        }
        SysMenuDrawProgressBar(241, i * 16 + 10, units[i].limitGauge >> 11, 6, r, g, b);
        SysMenuDrawTexturedRect(238, i * 16 + 9, 16, 0, 40, 10, 1, 0);
        // the command window covers what is left of the MP, more of it with every column
        if (BattleMenuWidgetGetState(WIDGET_COMMAND) != WIDGET_STATE_OPEN || (g_Pad0Keys & PAD_SQUARE)) {
            SysMenuDrawProgressBar(98, i * 16 + 9, units[i].barrierGauge >> 3, 4, 128, 0, 0);
            SysMenuDrawProgressBar(98, i * 16 + 14, units[i].mBarrierGauge >> 3, 4, 128, 64, 0);
            SysMenuDrawTexturedRect(95, i * 16 + 8, 160, 16, 38, 12, 1, 0);
        }
        if (units[g_BattleMenuPartySlot].commandColumns < 2 ||
            BattleMenuWidgetGetState(WIDGET_COMMAND) != WIDGET_STATE_OPEN || (g_Pad0Keys & PAD_SQUARE)) {
            if (alive) {
                SysMenuDrawDigitsWithoutLeadingZeroes(144, i * 16 + 8, g_BattleShownHp[i] >> 8, 4,
                                                      units[i].baseHp / 4 < g_BattleShownHp[i] >> 8 ? 7 : 6);
            } else {
                SysMenuDrawDigitsWithoutLeadingZeroes(144, i * 16 + 8, g_BattleShownHp[i] >> 8, 4, 2);
            }
            SysMenuDrawTexturedRect(172, i * 16 + 8, 216, 0, 4, 8, 1, 0);
        }
        if (units[g_BattleMenuPartySlot].commandColumns < 3 ||
            BattleMenuWidgetGetState(WIDGET_COMMAND) != WIDGET_STATE_OPEN || (g_Pad0Keys & PAD_SQUARE)) {
            SysMenuDrawDigitsWithoutLeadingZeroes(176, i * 16 + 8, units[i].baseHp, 4, alive ? 7 : 2);
        }
        if (alive) {
            SysMenuDrawDigitsWithoutLeadingZeroes(208, i * 16 + 8, g_BattleShownMp[i] >> 8, 4,
                                                  units[i].baseMp / 4 < g_BattleShownMp[i] >> 8 ? 7 : 6);
        } else {
            SysMenuDrawDigitsWithoutLeadingZeroes(208, i * 16 + 8, g_BattleShownMp[i] >> 8, 4, 2);
        }
        SysMenuSetDrawMode(0, 1, 0x3F, NULL);
    }
}

void BattleMenuDrawCommands(BattleMenuTables* tables) {
    s32 column;
    s32 row;
    s32 index;
    s32 x;
    s32 color;
    s32 id;
    s32 k;
    s32 width;
    s32 textX;
    const char* name;
    ActiveCharacterData* units = g_ActiveCharacters;

    if (BattleMenuWidgetGetState(WIDGET_ITEM) == WIDGET_STATE_OPEN ||
        BattleMenuWidgetGetState(WIDGET_MAGIC) == WIDGET_STATE_OPEN ||
        BattleMenuWidgetGetState(WIDGET_ENEMY_SKILL) == WIDGET_STATE_OPEN ||
        BattleMenuWidgetGetState(WIDGET_SUMMON) == WIDGET_STATE_OPEN ||
        BattleMenuWidgetGetState(WIDGET_TIFA_SLOTS) == WIDGET_STATE_OPEN ||
        BattleMenuWidgetGetState(WIDGET_CAIT_SITH_SLOTS) == WIDGET_STATE_OPEN) {
        return;
    }
    for (column = 0; column < units[g_BattleMenuPartySlot].commandColumns; column++) {
        s32 left = column * 44;
        s32 iconX = left + 6;

        for (row = 0; row < 4; row++) {
            textX = x = left + 6;
            if (column != 0) {
                x = left + 14;
            }
            index = column * 4 + row;
            id = units[g_BattleMenuPartySlot].commandMenu[index].id;
            if (id != 0xFF) {
                color =
                    (units[g_BattleMenuPartySlot].commandMenu[index].menuOptionFlags & MENU_OPTION_DISABLED) ? 0 : 7;
                if (id == CMD_LIMIT) {
                    // the letters of "Limit" cycle through the colours
                    name = SysKernGetString(TEXT_COMMAND, CMD_LIMIT, TEXT_NAME);
                    for (k = 0; k < 32; k++) {
                        if ((u8)name[k] == CHAR_END) {
                            break;
                        }
                        x = SysMenuDrawSingleLetter(x, row * 12 + 5, ((g_BattleMenuFrameCount >> 1) - k) & 7,
                                                    (u8)name[k]);
                    }
                    SysMenuSetDrawMode(0, 1, 0x3E, NULL);
                } else if (id == CMD_COIN) {
                    // Coin and Throw share a place
                    if (g_BattleMenuFrameCount & 0x40) {
                        SysMenuDrawString(column ? left + 14 : textX, row * 12 + 5,
                                          SysKernGetString(TEXT_COMMAND, CMD_COIN, TEXT_NAME), color);
                    } else {
                        SysMenuDrawString(column ? left + 14 : textX, row * 12 + 5,
                                          SysKernGetString(TEXT_COMMAND, CMD_THROW, TEXT_NAME), color);
                    }
                } else {
                    SysMenuDrawString(column ? left + 14 : textX, row * 12 + 5,
                                      SysKernGetString(TEXT_COMMAND, id, TEXT_NAME), color);
                    width = SysGetSingleStringWidth(
                        SysKernGetString(TEXT_COMMAND, units[g_BattleMenuPartySlot].commandMenu[index].id, TEXT_NAME));
                }
                if (units[g_BattleMenuPartySlot].commandMenu[index].menuOptionFlags & MENU_OPTION_MULTI_TARGET) {
                    SysMenuDrawTexturedRect(column ? width + iconX + 6 : iconX + width - 2, row * 12 + 7, 128, 8, 8, 8,
                                            2, 0);
                    SysMenuSetDrawMode(0, 1, 0x3F, NULL);
                }
            }
        }
    }
}

void BattleMenuDrawItems(void) {
    MenuScrollbar bar;
    MenuTable* table;
    s32 rows;
    s16 count;
    s16 scrollY;
    s32 anim;
    s16 topRow;
    s32 index;
    s32 disabled;
    s32 color;
    s16 i;
    BattleItemEntry* items = g_BattleItemList;

    table = &g_BattleMenuTables[g_BattleMenuPartySlot].item;
    if (g_BattleItemMenuRowCount >= 4) {
        bar.visibleRows = 3;
        bar.totalRows = g_BattleItemMenuRowCount * 2;
        bar.topRow = table->rowOffset;
        setRECT(&bar.track, 307, 3, 10, 50);
        SysMenuDrawScrollbar(&bar);
    }
    rows = 3;
    anim = table->scrollAnimY;
    topRow = table->rowOffset;
    scrollY = (s8)anim * 4;
    if (anim * 4 != 0) {
        rows = 4;
    }
    for (i = 0; i < rows; i++) {
        index = topRow + i;
        if (g_BattleMenuCursorAction == CURSOR_ACTION_ITEM || g_BattleMenuCursorAction == CURSOR_ACTION_W_ITEM) {
            disabled = items[index].restrictionMask & ITEM_RESTRICT_BATTLE;
        } else {
            disabled = items[index].restrictionMask & ITEM_RESTRICT_THROW;
        }
        color = disabled ? 0 : 7;
        if (items[index].id != 0xFFFF) {
            s32 iconY = i * 16 + 4;
            s32 y;

            BattleMenuDrawItemIcon(47, anim * 4 + iconY, items[index].id, 0);
            y = i * 16 + 8;
            SysMenuDrawSingleFontLetter(183, anim * 4 + y, 0xD5, color);
            SysMenuDrawDigitsWithoutLeadingZeroes(189, anim * 4 + y, items[index].count, 2, color);
        }
    }
    SysMenuSetDrawMode(0, 1, 0x3F, NULL);
    SysMenuDebugMark(8);
    count = rows;
    for (i = 0; i < count; i++) {
        index = topRow + i;
        if (g_BattleMenuCursorAction == CURSOR_ACTION_ITEM || g_BattleMenuCursorAction == CURSOR_ACTION_W_ITEM) {
            disabled = items[index].restrictionMask & ITEM_RESTRICT_BATTLE;
        } else {
            disabled = items[index].restrictionMask & ITEM_RESTRICT_THROW;
        }
        color = disabled ? 0 : 7;
        if (items[index].id != 0xFFFF) {
            u8* name = SysKernGetString(TEXT_ITEM, items[index].id, TEXT_NAME);
            s32 y = i * 16 + 6;

            SysMenuDrawString(65, scrollY + y, name, color);
        }
    }
    BattleMenuSetListClip(WIDGET_ITEM);
}

void BattleMenuDrawLimits(void) {
    RECT texWindow;
    u8* limitIds;
    s32 charId;
    s16 i;

    if (Savemap.partyID[g_BattleMenuLimitSlot] == CHAR_EMPTY) {
        return;
    }
    limitIds = g_ActiveCharacters[g_BattleMenuLimitSlot].limits.limitId;
    SysMenuDebugMark(8);
    for (i = 0; i < g_BattleLimitCount; i++) {
        SysMenuDrawString(8, i * 15 + 10, SysKernGetString(TEXT_LIMIT, limitIds[i], TEXT_NAME), 7);
    }
    SysMenuDrawTexturedRect(5, 4, 56, 0, 24, 6, 1, 0);
    SysMenuDrawTexturedRect(34, 4, 200, 24, 26, 6, 1, 0);
    charId = g_BattleCharIdToCharId[Savemap.partyID[g_BattleMenuLimitSlot]];
    SysMenuDrawTexturedRect(60, 2, g_BattleLimitLevelDigitU[Savemap.party[charId].limit_level - 1], 16, 8, 8, 1, 0);
    SetTile(&g_BattleLimitTintTiles[g_dbIndex]);
    SetSemiTrans(&g_BattleLimitTintTiles[g_dbIndex], 1);
    setXY0(&g_BattleLimitTintTiles[g_dbIndex], 3, 3);
    setWH(&g_BattleLimitTintTiles[g_dbIndex], 130, g_BattleLimitTintHeights[g_BattleLimitCount - 1] - 6);
    setRGB0(&g_BattleLimitTintTiles[g_dbIndex], 144, 0, 0);
    AddPrim(g_CurrentOT, &g_BattleLimitTintTiles[g_dbIndex]);
    setRECT(&texWindow, 0, 0, 256, 256);
    SysMenuSetDrawMode(0, 1, 0x3F, &texWindow);
}

// What the spell under the cursor costs, and how often it can still be cast on all targets or four times.
void BattleMenuDrawMpCost(s32 x, s32 y, s32 list) {
    RECT texWindow;
    MagicRecord* spells;
    s32 index;

    SysMenuDrawTexturedRect(x + 3, y, 0, 16, 40, 16, 1, 0);
    switch (list) {
    case MP_COST_MAGIC:
        spells = &g_ActiveCharacters[g_BattleMenuPartySlot].enabledMagic[MAGIC_START];
        index = g_BattleMenuTables[g_BattleMenuPartySlot].magic.column +
                g_BattleMenuTables[g_BattleMenuPartySlot].magic.row * 3 +
                g_BattleMenuTables[g_BattleMenuPartySlot].magic.rowOffset * 3;
        if (spells[index].id != 0xFF && spells[index].quadraAttacksLeft) {
            SysMenuSetDrawMode(0, 1, 0x3F, NULL);
            SysMenuDrawString(x - 5, y + 39, SysKernGetString(TEXT_COMMAND, 14, TEXT_NAME), 7);
        }
        break;
    case MP_COST_SUMMON:
        spells = &g_ActiveCharacters[g_BattleMenuPartySlot].enabledMagic[SUMMON_START];
        index = g_BattleMenuTables[g_BattleMenuPartySlot].summon.column +
                g_BattleMenuTables[g_BattleMenuPartySlot].summon.row +
                g_BattleMenuTables[g_BattleMenuPartySlot].summon.rowOffset;
        break;
    case MP_COST_ENEMY_SKILL:
        spells = &g_ActiveCharacters[g_BattleMenuPartySlot].enabledMagic[ENEMY_SKILL_START];
        index = g_BattleMenuTables[g_BattleMenuPartySlot].enemySkill.column +
                g_BattleMenuTables[g_BattleMenuPartySlot].enemySkill.row * 2 +
                g_BattleMenuTables[g_BattleMenuPartySlot].enemySkill.rowOffset * 2;
        break;
    }
    if (spells[index].id != 0xFF) {
        if (list != 2) {
            if (spells[index].allAttacksLeft) {
                SysMenuSetDrawMode(0, 1, 0x3F, NULL);
                SysMenuDrawString(x - 5, y + 28, SysKernGetString(TEXT_COMMAND, 15, TEXT_NAME), 7);
                if (spells[index].allAttacksLeft != 0xFF) {
                    SysMenuDrawDigitsWithoutLeadingZeroes(x + 19, y + 30, spells[index].allAttacksLeft, 2, 7, 0);
                } else {
                    SysMenuDrawTexturedRect(x + 19, y + 30, 144, 96, 16, 8, 6, 0);
                }
                SysMenuDrawTexturedRect(x + 35, y + 30, 120, 8, 8, 8, 7, 0);
            }
            if (spells[index].quadraAttacksLeft) {
                if (spells[index].quadraAttacksLeft != 0xFF) {
                    SysMenuDrawDigitsWithoutLeadingZeroes(x + 19, y + 42, spells[index].quadraAttacksLeft, 2, 7, 0);
                } else {
                    SysMenuDrawTexturedRect(x + 19, y + 42, 144, 96, 16, 8, 6, 0);
                }
                SysMenuDrawTexturedRect(x + 35, y + 42, 120, 8, 8, 8, 7, 0);
            }
        }
        SysMenuDrawDigitsWithoutLeadingZeroes(x, y + 18, spells[index].mpCost, 3, 7);
    }
    SysMenuDrawDigitsWithoutLeadingZeroes(x + 25, y + 18, g_ActiveCharacters[g_BattleMenuPartySlot].mp, 3, 7);
    SysMenuDrawTexturedRect(x + 21, y + 18, 216, 0, 4, 8, 1, 0);
}

void BattleMenuDrawMagic(void) {
    MenuScrollbar bar;
    s16 scrollY;
    s16 first;
    MenuTable* table;
    MagicRecord* spells;
    s32 rows;
    s32 anim;
    s16 i;
    s32 j;

    table = &g_BattleMenuTables[g_BattleMenuPartySlot].magic;
    bar.visibleRows = 3;
    bar.totalRows = NUM_MAGICS / 3;
    bar.topRow = table->rowOffset;
    setRECT(&bar.track, 238, 3, 10, 50);
    spells = &g_ActiveCharacters[g_BattleMenuPartySlot].enabledMagic[MAGIC_START];
    SysMenuDrawScrollbar(&bar);
    rows = 3;
    anim = table->scrollAnimY;
    scrollY = (s8)anim * 4;
    first = table->rowOffset * 3;
    SysMenuDebugMark(4);
    if (anim * 4 != 0) {
        rows = 4;
    }
    for (i = 0; i < rows; i++) {
        for (j = 0; j < 3; j++) {
            s32 firstIndex = first;
            s32 offsetY = anim * 4;
            s32 rowIndex = i * 3;
            s32 y = i * 16 + 6;
            s32 index = rowIndex + (j + firstIndex);

            if (spells[index].id != 0xFF) {
                SysMenuDrawString(j * 78 + 21, offsetY + y, SysKernGetString(TEXT_MAGIC, spells[index].id, TEXT_NAME),
                                  (spells[index].menuOptionFlags & MENU_OPTION_DISABLED) ? 0 : 7);
            }
        }
    }
    for (i = 0; i < rows; i++) {
        for (j = 0; j < 3; j++) {
            s32 y = i * 16 + 8;
            s32 index = i * 3 + (j + first);

            if (spells[index].id != 0xFF && (spells[index].menuOptionFlags & MENU_OPTION_MULTI_TARGET)) {
                SysMenuDrawTexturedRect(j * 78 + 73, scrollY + y, 128, 8, 8, 8, 2, 0);
            }
        }
    }
    BattleMenuDrawMpCost(264, 0, MP_COST_MAGIC);
    BattleMenuSetListClip(WIDGET_MAGIC);
}

void BattleMenuDrawSummons(void) {
    MenuScrollbar bar;
    MenuTable* table;
    MagicRecord* summons;
    s32 anim;
    s16 topRow;
    s32 index;
    s16 rows;
    s16 i;

    table = &g_BattleMenuTables[g_BattleMenuPartySlot].summon;
    bar.visibleRows = 3;
    bar.totalRows = NUM_SUMMONS;
    bar.topRow = table->rowOffset;
    setRECT(&bar.track, 238, 3, 10, 50);
    summons = &g_ActiveCharacters[g_BattleMenuPartySlot].enabledMagic[SUMMON_START];
    SysMenuDrawScrollbar(&bar);
    anim = table->scrollAnimY;
    topRow = table->rowOffset;
    SysMenuDebugMark(9);
    rows = anim * 4 != 0 ? 4 : 3;
    for (i = 0; i < rows; i++) {
        index = topRow + i;
        if (summons[index].id != 0xFF) {
            s32 offsetY = anim * 4;
            u8* name = SysKernGetString(TEXT_SUMMON, summons[index].id, TEXT_NAME);
            s32 y = i * 16 + 6;

            SysMenuDrawString(56, offsetY + y, name, (summons[index].menuOptionFlags & MENU_OPTION_DISABLED) ? 0 : 7);
        }
    }
    SysMenuSetDrawMode(0, 1, 0x3E, NULL);
    BattleMenuDrawMpCost(264, 0, MP_COST_SUMMON);
    BattleMenuSetListClip(WIDGET_SUMMON);
}

void BattleMenuDrawEnemySkills(void) {
    MenuScrollbar bar;
    MenuTable* table;
    MagicRecord* skills;
    s32 anim;
    s32 topRow;
    s32 index;
    s32 j;
    s32 rows;
    s16 i;

    table = &g_BattleMenuTables[g_BattleMenuPartySlot].enemySkill;
    bar.visibleRows = 3;
    bar.totalRows = NUM_ENEMY_SKILLS / 2;
    bar.topRow = table->rowOffset;
    setRECT(&bar.track, 238, 3, 10, 50);
    skills = &g_ActiveCharacters[g_BattleMenuPartySlot].enabledMagic[ENEMY_SKILL_START];
    SysMenuDrawScrollbar(&bar);
    anim = table->scrollAnimY;
    topRow = table->rowOffset;
    rows = 3;
    if (anim * 4 != 0) {
        rows = 4;
    }
    for (i = 0; i < rows; i++) {
        for (j = 0; j < 2; j++) {
            s32 first = (s16)(topRow * 2);
            s32 offsetY = anim * 4;
            s32 y = i * 16 + 6;

            index = 2;
            index *= i;
            index += j + first;
            if (skills[index].id != 0xFF) {
                SysMenuDrawString(j * 120 + 24, offsetY + y,
                                  SysKernGetString(TEXT_ENEMY_SKILL, skills[index].id, TEXT_NAME),
                                  (skills[index].menuOptionFlags & MENU_OPTION_DISABLED) ? 0 : 7);
            }
        }
    }
    SysMenuSetDrawMode(0, 1, 0x3E, NULL);
    BattleMenuDrawMpCost(264, 0, MP_COST_ENEMY_SKILL);
    BattleMenuSetListClip(WIDGET_ENEMY_SKILL);
}

// The amount to throw, what is left and what the party has, over a drifting background.
void BattleMenuDrawCoin(void) {
    RECT texWindow;

    SysMenuDrawString(10, 6, g_BattleCoinTitleText, 7);
    SysMenuDrawString(COIN_LABEL_X, 19, g_BattleCoinAmountText, 5);
    SysMenuDrawString(COIN_LABEL_X, 31, g_BattleCoinRemainingText, 5);
    SysMenuDrawString(COIN_LABEL_X, 43, g_BattleCoinHeldText, 5);
    SysMenuDrawDigitsWithoutLeadingZeroes(COIN_VALUE_X, 21, g_BattleCoinAmount, 10, 7);
    SysMenuDrawDigitsWithoutLeadingZeroes(COIN_VALUE_X, 33, Savemap.gil - g_BattleCoinAmount, 10, 7);
    SysMenuDrawDigitsWithoutLeadingZeroes(COIN_VALUE_X, 45, Savemap.gil, 10, 7);
    setRECT(&texWindow, 0, 0, 256, 256);
    SysMenuSetDrawMode(0, 1, 0x3F, &texWindow);
    SetSprt(g_PolyPtr.sprt);
    SetShadeTex(g_PolyPtr.sprt, 1);
    g_PolyPtr.sprt->x0 = 3;
    g_PolyPtr.sprt->y0 = 3;
    g_PolyPtr.sprt->u0 = ((g_BattleMenuFrameCount * 2) & 0x3F) + 3;
    g_PolyPtr.sprt->v0 = 3 - (g_BattleMenuFrameCount & 0x1F);
    g_PolyPtr.sprt->w = COIN_BACKGROUND_WIDTH;
    g_PolyPtr.sprt->h = 52;
    g_PolyPtr.sprt->clut = GetClut(272, MENU_CLUT_Y);
    AddPrim(g_CurrentOT, g_PolyPtr.sprt++);
    setRECT(&texWindow, 192, 32, 64, 32);
    SysMenuSetDrawMode(0, 1, 0x1F, &texWindow);
}

void BattleMenuDrawTargetStatus(void) {
    MenuHpMpBar bar;
    ActiveCharacterData* units = g_ActiveCharacters;
    s16 i;
    s16 present;
    s32 alive;
    s32 bit;
    s32 bit2;

    SysMenuDebugMark(6);
    for (i = 0; i < NUM_PARTY; i++) {
        if (Savemap.partyID[i] != CHAR_EMPTY) {
            alive = (u16)g_BattleData.actors[i].displayStatus ^ STATUS_DEATH;
            SysMenuDrawString(8, i * 16 + 8, Savemap.party[g_BattleCharIdToCharId[Savemap.partyID[i]]].name,
                              (alive & STATUS_DEATH) ? 7 : 2);
        }
    }
    for (i = 0; i < NUM_PARTY; i++) {
        if (Savemap.partyID[i] != CHAR_EMPTY) {
            present = g_BattleData.unitPresentMask & (1 << i);
            switch (g_BattleTargetStatusKind) {
            case TARGET_STATUS_HP:
                if (present) {
                    SysMenuDrawDigitsWithoutLeadingZeroes(TARGET_STATUS_X, i * 16 + 10, g_BattleShownHp[i] >> 8, 4,
                                                          units[i].baseHp / 4 < (g_BattleShownHp[i] >> 8) ? 7 : 6);
                } else {
                    SysMenuDrawDigitsWithoutLeadingZeroes(TARGET_STATUS_X, i * 16 + 10, g_BattleShownHp[i] >> 8, 4, 2);
                }
                SysMenuDrawTexturedRect(TARGET_STATUS_X + 28, i * 16 + 10, 216, 0, 4, 8, 1, 0);
                SysMenuDrawDigitsWithoutLeadingZeroes(TARGET_STATUS_X + 32, i * 16 + 10, units[i].baseHp, 4,
                                                      present ? 7 : 2);
                bar.x = TARGET_STATUS_X;
                bar.y = i * 16 + 18;
                bar.w = 60;
                bar.h = 1;
                bar.barValue = g_BattleHpBarValue[i] >> 8;
                bar.fillValue = g_BattleHpBarFill[i] >> 8;
                bar.max = units[i].baseHp;
                bar.barMode = g_BattleHpBarModes[i];
                bar.r = 0;
                bar.g = 128;
                bar.b = 255;
                SysMenuDrawHpMpBar(&bar);
                break;
            case TARGET_STATUS_MP:
                if (present) {
                    SysMenuDrawDigitsWithoutLeadingZeroes(TARGET_STATUS_X, i * 16 + 10, g_BattleShownMp[i] >> 8, 4,
                                                          units[i].baseMp / 4 < (g_BattleShownMp[i] >> 8) ? 7 : 6);
                } else {
                    SysMenuDrawDigitsWithoutLeadingZeroes(TARGET_STATUS_X, i * 16 + 10, g_BattleShownMp[i] >> 8, 4, 2);
                }
                SysMenuDrawTexturedRect(TARGET_STATUS_X + 28, i * 16 + 10, 216, 0, 4, 8, 1, 0);
                SysMenuDrawDigitsWithoutLeadingZeroes(TARGET_STATUS_X + 32, i * 16 + 10, units[i].baseMp, 4,
                                                      present ? 7 : 2);
                bar.x = TARGET_STATUS_X;
                bar.y = i * 16 + 18;
                bar.w = 60;
                bar.h = 1;
                bar.barValue = g_BattleMpBarValue[i] >> 8;
                bar.fillValue = g_BattleMpBarFill[i] >> 8;
                bar.max = units[i].baseMp;
                bar.barMode = g_BattleMpBarModes[i];
                bar.r = 0;
                bar.g = 255;
                bar.b = 128;
                SysMenuDrawHpMpBar(&bar);
                break;
            case TARGET_STATUS_CONDITION:
                g_BattlePartyShownStatusMasks[i] &= ~STATUS_UNNAMED;
                if (!(g_BattleMenuFrameCount & 0xF) ||
                    (bit2 = 1 << g_BattleShownStatus[i], !(g_BattlePartyShownStatusMasks[i] & bit2))) {
                    if (g_BattlePartyShownStatusMasks[i] != 0) {
                        do {
                            g_BattleShownStatus[i] = (g_BattleShownStatus[i] + 1) % NUM_NAMED_STATUSES;
                            bit = 1 << g_BattleShownStatus[i];
                        } while (!(g_BattlePartyShownStatusMasks[i] & bit));
                    }
                }
                if (g_BattlePartyShownStatusMasks[i] != 0) {
                    SysMenuDrawString(TARGET_CONDITION_X, i * 16 + 8, g_BattleLongStatusNames[g_BattleShownStatus[i]],
                                      3);
                }
                break;
            }
        }
    }
    SysMenuDrawTexturedRect(6, 3, 128, 16, 26, 5, 1, 0);
    switch (g_BattleTargetStatusKind) {
    case TARGET_STATUS_HP:
        SysMenuDrawTexturedRect(TARGET_STATUS_X + 4, 3, 80, 0, 16, 5, 1, 0);
        break;
    case TARGET_STATUS_MP:
        SysMenuDrawTexturedRect(TARGET_STATUS_X + 4, 3, 96, 0, 16, 5, 1, 0);
        break;
    case TARGET_STATUS_CONDITION:
        SysMenuDrawTexturedRect(TARGET_CONDITION_TITLE_X, 3, 128, 24, 32, 5, 1, 0);
        break;
    }
}

void BattleMenuDrawManipulate(void) {
    MenuScrollbar bar; // unused, but the original has room for it on the stack
    BattleManipulateAttack* attacks;
    MenuTable* table;
    s32 anim;
    s16 rows;
    s16 i;

    attacks = g_BattleManipulateAttacks[g_BattleManipulatedEnemy];
    table = &g_BattleMenuTables[0].manipulate;
    anim = table->scrollAnimY;
    SysMenuDebugMark(9);
    rows = 3;
    if (anim * 4 != 0) {
        rows = 4;
    }
    for (i = 0; i < rows; i++) {
        s32 top = 6;

        SysMenuDrawString(8, anim * 4 + (i * 16 + top),
                          SysKernGetString(TEXT_ENEMY_ATTACK, attacks[table->rowOffset + i].attackIndex, TEXT_NAME), 7);
    }
    SysMenuSetDrawMode(0, 1, 0x3E, NULL);
    BattleMenuSetListClip(WIDGET_MANIPULATE);
}

void BattleCaitSithSlotsReset(void) {
    s32 i;

    for (i = 0; i < NUM_CAIT_SITH_REELS; i++) {
        g_BattleReelStopped[i] = 0;
    }
    g_BattleReelInputDelay = 10;
    g_BattleReelsStoppedCount = 0;
    g_BattleReelSpeed = 2;
}

s32 BattleCaitSithSlotsGetState(void) {
    if (!g_BattleReelStopped[0]) {
        return REELS_SPINNING;
    }
    if (g_BattleReelsStoppedCount == NUM_CAIT_SITH_REELS) {
        return REELS_STOPPED;
    }
    return REELS_STOPPING;
}

// The first reel stops where the button is pressed. Depending on what it shows and on chance the other two
// may then slip on for up to four symbols until they show the same.
void BattleMenuDrawCaitSithSlots(void) {
    s32 i;
    s32 j;
    s32 texX;
    s32 texY;
    s32 top;
    s32 scrollY;
    s32 clutY;
    s32 frames;
    s32 x;
    u8 u;
    u8 v;

    x = 108;
    SysMenuDrawReelShade(x, 3, NUM_CAIT_SITH_REELS * 32, 50);
    for (i = 0; i < NUM_CAIT_SITH_REELS; i++) {
        if (!g_BattleReelStopped[i]) {
            g_BattleReelPositions[i]++;
        } else if (g_BattleReelPositions[i] & (g_BattleReelFramesPerSymbol[g_BattleReelSpeed] - 1)) {
            g_BattleReelPositions[i]++;
        } else {
            switch (i) {
            case 1:
                if (g_CaitSithReelsRigged && g_CaitSithReelResults[0] != g_CaitSithReelResults[1] &&
                    g_CaitSithReelNudges[0] != 0) {
                    g_CaitSithReelNudges[0]--;
                    g_BattleReelPositions[1]++;
                }
                break;
            case 2:
                if (g_CaitSithReelsRigged) {
                    if (g_CaitSithReelResults[1] != g_CaitSithReelResults[2] && g_CaitSithReelNudges[1] != 0) {
                        g_CaitSithReelNudges[1]--;
                        g_BattleReelPositions[2]++;
                    }
                } else if (g_CaitSithReelResults[0] == g_CaitSithReelResults[1] &&
                           g_CaitSithReelResults[0] == g_CaitSithReelResults[2]) {
                    g_BattleReelPositions[2]++;
                }
                break;
            }
        }
    }
    switch (g_BattleMenuLimitSlot) {
    case 0:
        texX = 320;
        texY = 0;
        break;
    case 1:
        texX = 320;
        texY = 256;
        break;
    case 2:
        texX = 384;
        texY = 256;
        break;
    }
    for (i = 0; i < NUM_CAIT_SITH_REELS; i++) {
        frames = g_BattleReelFramesPerSymbol[g_BattleReelSpeed];
        x = i * 32 + 108;
        top = (g_BattleReelPositions[i] >> (g_BattleReelSpeed + 1)) & 0xF;
        scrollY = (48 / frames) * (g_BattleReelPositions[i] & (frames - 1));
        for (j = 0; j < 3; j++) {
            u = g_CaitSithSymbolUVs[i][g_CaitSithReels[i][(j - top) & 0xF]].u;
            v = g_CaitSithSymbolUVs[i][g_CaitSithReels[i][(j - top) & 0xF]].v;
            SetPolyFT4(g_PolyPtr.ft4);
            SetShadeTex(g_PolyPtr.ft4, 1);
            g_PolyPtr.ft4->x0 = x;
            g_PolyPtr.ft4->y0 = scrollY + j * 48 - 44;
            g_PolyPtr.ft4->x1 = x + 32;
            g_PolyPtr.ft4->y1 = scrollY + j * 48 - 44;
            g_PolyPtr.ft4->x2 = x;
            g_PolyPtr.ft4->y2 = scrollY + j * 48 + 4;
            g_PolyPtr.ft4->x3 = x + 32;
            g_PolyPtr.ft4->y3 = scrollY + j * 48 + 4;
            g_PolyPtr.ft4->u0 = u;
            g_PolyPtr.ft4->v0 = v;
            g_PolyPtr.ft4->u1 = u + 32;
            g_PolyPtr.ft4->v1 = v;
            g_PolyPtr.ft4->u2 = u;
            g_PolyPtr.ft4->v2 = v + 48;
            g_PolyPtr.ft4->u3 = u + 32;
            g_PolyPtr.ft4->v3 = v + 48;
            clutY = 482;
            if (g_CaitSithReels[i][(j - top) & 0xF] == 0) {
                clutY = 481;
            }
            g_PolyPtr.ft4->clut = GetClut(16, clutY);
            g_PolyPtr.ft4->tpage = GetTPage(0, 2, texX, texY);
            AddPrim(g_CurrentOT, g_PolyPtr.ft4);
            g_PolyPtr.ft4++;
        }
    }
    if (g_BattleReelInputDelay != 0) {
        g_BattleReelInputDelay--;
    }
    if ((g_Pad0KeysPressed & PAD_CIRCLE) && g_BattleReelInputDelay == 0 && !g_SavemapBusy) {
        switch (g_BattleReelsStoppedCount) {
        case 1:
            if (g_CaitSithReelsRigged) {
                g_CaitSithReelNudges[0] = 4;
            }
            break;
        case 2:
            if (g_CaitSithReelsRigged) {
                g_CaitSithReelNudges[1] = 4;
            }
            break;
        }
        if (g_BattleReelsStoppedCount == 0) {
            g_CaitSithReelsRigged = 0;
            switch (g_CaitSithReelResults[0]) {
            case 0:
                if (!(Savemap.time & 0x3F)) {
                    g_CaitSithReelsRigged = 1;
                }
                break;
            case 1:
            case 5:
                if (!(Savemap.time & 1)) {
                    g_CaitSithReelsRigged = 1;
                }
                break;
            case 3:
                if (!(Savemap.time & 3)) {
                    g_CaitSithReelsRigged = 1;
                }
                break;
            case 2:
            case 4:
                g_CaitSithReelsRigged = 1;
                break;
            }
        }
        g_BattleReelStopped[g_BattleReelsStoppedCount] = 1;
        if (g_BattleReelsStoppedCount < NUM_CAIT_SITH_REELS + 1) {
            if (g_BattleReelsStoppedCount == NUM_CAIT_SITH_REELS - 1) {
                BattlePlaySoundSlot3(SOUND_REEL_STOP);
            }
            g_BattleReelsStoppedCount++;
        }
    }
    for (i = 0; i < NUM_CAIT_SITH_REELS; i++) {
        top = g_BattleReelPositions[i] & (g_BattleReelFramesPerSymbol[g_BattleReelSpeed] - 1);
        top = ((g_BattleReelPositions[i] >> (g_BattleReelSpeed + 1)) & 0xF) + (top != 0);
        g_CaitSithReelResults[i] = g_CaitSithReels[i][(1 - top) & 0xF];
    }
    BattleMenuSetListClip(WIDGET_CAIT_SITH_SLOTS);
}

void BattleCaitSithSlotsStoreResult(void) {
    s32 i;
    s32 symbol;

    for (i = 0; i < NUM_CAIT_SITH_REELS; i++) {
        symbol = (1 - ((g_BattleReelPositions[i] >> (g_BattleReelSpeed + 1)) & 0xF)) & 0xF;
        g_BattleData.caitSithRolls[i] = g_CaitSithReels[i][symbol];
    }
}

// One reel for every Limit that has been learned
void BattleTifaSlotsReset(void) {
    s32 i;
    s32 limitCount;

    for (i = 0; i < NUM_TIFA_REELS; i++) {
        g_BattleReelStopped[i] = 0;
    }
    g_BattleReelInputDelay = 10;
    g_BattleReelSpeed = 2;
    g_BattleReelsStoppedCount = 0;
    switch (Savemap.party[CHAR_TIFA].limit_level) {
    case 1:
        limitCount = 3;
        break;
    case 2:
        limitCount = 6;
        break;
    case 3:
        limitCount = 9;
        break;
    case 4:
        limitCount = 10;
        break;
    }
    g_TifaReelCount = 0;
    for (i = 0; i < limitCount; i++) {
        if ((Savemap.party[CHAR_TIFA].limit_learn >> i) & 1) {
            g_TifaReelIds[g_TifaReelCount] = i;
            g_TifaReelCount++;
        }
    }
}

s32 BattleTifaSlotsGetState(void) {
    if (!g_BattleReelStopped[0]) {
        return REELS_SPINNING;
    }
    if (g_BattleReelsStoppedCount == g_TifaReelCount) {
        return REELS_STOPPED;
    }
    return REELS_STOPPING;
}

void BattleMenuDrawTifaSlots(void) {
    s32 i;
    s32 j;
    s32 left;
    s16 u;

    left = 160 - g_TifaReelCount * 16;
    SysMenuDrawReelShade(left, 3, g_TifaReelCount * 32, 50);
    for (i = 0; i < g_TifaReelCount; i++) {
        for (j = 0; j < 5; j++) {
            switch (g_TifaReels[g_TifaReelIds[i]][(j - g_BattleReelPositions[i] / 4) & 0xF]) {
            case TIFA_REEL_YEAH:
                u = 160;
                break;
            case TIFA_REEL_HIT:
                u = 192;
                break;
            case TIFA_REEL_MISS:
                u = 224;
                break;
            }
            SysMenuDrawTexturedRect(left + i * 32, j * 16 + (s16)((g_BattleReelPositions[i] & 3) * 4 - 12), u, 64, 32,
                                    16, 11, 0);
        }
    }
    SysMenuSetDrawMode(0, 1, 0x5F, NULL);
    BattleMenuSetListClip(WIDGET_TIFA_SLOTS);
    // a stopped reel goes on to the next whole symbol
    for (i = 0; i < g_TifaReelCount; i++) {
        if (!g_BattleReelStopped[i]) {
            g_BattleReelPositions[i]++;
        } else if (g_BattleReelPositions[i] & 3) {
            g_BattleReelPositions[i]++;
        }
    }
    if (g_BattleReelInputDelay != 0) {
        g_BattleReelInputDelay--;
    }
    if ((g_Pad0KeysPressed & PAD_CIRCLE) && g_BattleReelInputDelay == 0 && !g_SavemapBusy) {
        g_BattleReelStopped[g_BattleReelsStoppedCount] = 1;
        if (g_BattleReelsStoppedCount < g_TifaReelCount) {
            if (++g_BattleReelsStoppedCount == g_TifaReelCount) {
                BattlePlaySoundSlot3(SOUND_REEL_STOP);
            }
        }
    }
}

void BattleTifaSlotsStoreResult(void) {
    s32 i;

    for (i = 0; i < g_TifaReelCount; i++) {
        g_BattleData.tifaReels[i] = g_TifaReels[g_TifaReelIds[i]][(2 - g_BattleReelPositions[i] / 4) & 0xF];
    }
}

void BattleHandicapResetInput(void) {
    g_HandicapInputFlag = 0;
    g_BattleReelInputDelay = 10;
}

// The reels to choose from are in the file loaded to the battle buffer: by seed, reel and round.
void BattleHandicapLoadReel(void) {
    s32* reels = (s32*)BATTLE_LOAD_BUFFER;
    s32 i;

    for (i = 0; i < 3; i++) {
        g_HandicapReels[g_HandicapRound * 3 + i] = reels[g_HandicapReelSeed * 21 + i * 7 + g_HandicapRound];
    }
}

s32 BattleHandicapIsReelStopped(void) { return g_HandicapReelStopped[g_HandicapRound]; }

s32 BattleAbsS32(s32 value) { return value < 0 ? -value : value; }

void BattleMenuDrawHandicap(void) {
    RECT texWindow;
    s32 i;
    s32 j;
    s32 reelCount;
    s32 left;
    s32 symbol;
    s32 points;
    s32 y;
    s32 scrollY;
    s32 u;
    s32 v;
    s32 top;
    s32 halfWidth;
    u8* text;

    switch (g_HandicapState) {
    case HANDICAP_STATE_MENU:
        Savemap.memory_bank_1[BANK1_ARENA_ROUND] = g_HandicapRound + 1;
        SysMenuDrawString(16, 8, g_HandicapTitleText, 7);
        SysMenuDrawString(46, 28, g_HandicapOptionsText, 7);
        points = Savemap.memory_bank_1[BANK1_BATTLE_POINTS] + (Savemap.memory_bank_1[BANK1_BATTLE_POINTS + 1] << 8) +
                 (Savemap.memory_bank_1[BANK1_BATTLE_POINTS + 2] << 16) +
                 (Savemap.memory_bank_1[BANK1_BATTLE_POINTS + 3] << 24);
        SysMenuDrawString(176, 12, g_HandicapTexts[0], 5);
        SysMenuDrawDigitsWithoutLeadingZeroes(240, 28, points, 10, 7);
        break;
    case HANDICAP_STATE_SPIN:
        // the reels of the earlier rounds stay in view
        reelCount = g_HandicapRound + 1;
        left = 160 - reelCount * 16;
        SysMenuDrawReelShade(left, 3, reelCount * 32, 50);
        for (i = 0; i < reelCount; i++) {
            for (j = 0; j < 4; j++) {
                top = g_HandicapReelPositions[i] / 8 + 1;
                symbol = HANDICAP_ID(g_HandicapReels[i * 3 + BattleAbsS32((j - top) % 3)]);
                y = j * 32;
                u = symbol % 5;
                v = symbol / 5;
                u *= 32;
                v *= 32;
                scrollY = (g_HandicapReelPositions[i] & 7) * 4 - 52;
                y += scrollY;
                SetSprt(g_PolyPtr.sprt);
                SetShadeTex(g_PolyPtr.sprt, 1);
                g_PolyPtr.sprt->x0 = left + i * 32;
                g_PolyPtr.sprt->y0 = y;
                g_PolyPtr.sprt->u0 = u;
                g_PolyPtr.sprt->v0 = v;
                g_PolyPtr.sprt->w = 32;
                g_PolyPtr.sprt->h = 32;
                g_PolyPtr.sprt->clut = GetClut(288, g_HandicapSymbolCluts[symbol] + MENU_CLUT_Y);
                AddPrim(g_CurrentOT, g_PolyPtr.sprt++);
            }
        }
        setRECT(&texWindow, 0, 0, 256, 256);
        SysMenuSetDrawMode(0, 1, 0x58, texWindow); // BUG: passed by value
        BattleMenuSetListClip(WIDGET_HANDICAP);
        for (i = 0; i < reelCount; i++) {
            if (!g_HandicapReelStopped[i]) {
                g_HandicapReelPositions[i]++;
            } else if (g_HandicapReelPositions[i] & 7) {
                g_HandicapReelPositions[i]++;
            }
        }
        if (g_BattleReelInputDelay != 0) {
            g_BattleReelInputDelay--;
        }
        if ((g_Pad0KeysPressed & PAD_CIRCLE) && g_BattleReelInputDelay == 0 && !g_SavemapBusy) {
            g_HandicapReelStopped[g_HandicapRound] = 1;
            BattlePlaySoundSlot3(SOUND_REEL_STOP);
        }
        break;
    case HANDICAP_STATE_START:
        text = g_HandicapTexts[1];
        halfWidth = SysGetSingleStringWidth(text) / 2;
        SysMenuDrawString(160 - halfWidth, 22, text, g_BattleMenuFrameCount & 7);
        break;
    case HANDICAP_STATE_RESULT:
        SysMenuDrawString(137, 28, g_HandicapLongNames[0], 7);
        SysMenuDrawString(85, 12, g_HandicapLongNames[HANDICAP_ID(HANDICAP_SYMBOL(g_HandicapRound, 1)) + 1],
                          g_BattleMenuFrameCount & 7);
        break;
    case HANDICAP_STATE_INTRO:
        text = g_HandicapTexts[2];
        halfWidth = SysGetSingleStringWidth(text) / 2;
        SysMenuDrawString(160 - halfWidth, 12, text, g_BattleMenuFrameCount & 7);
        break;
    case HANDICAP_STATE_DONE:
        break;
    }
}

// BUG: no value with an empty party
s32 BattleMenuGetLastActivePartyId(void) {
    s32 i;
    s32 id;

    for (i = 0; i < NUM_PARTY; i++) {
        if (Savemap.partyID[i] != CHAR_EMPTY) {
            id = Savemap.partyID[i];
        }
    }
    return id;
}

// BUG: no value with an empty party
s32 BattleMenuGetLastActivePartyIndex(void) {
    s32 i;
    s32 slot;

    for (i = 0; i < NUM_PARTY; i++) {
        if (Savemap.partyID[i] != CHAR_EMPTY) {
            slot = i;
        }
    }
    return slot;
}

s32 BattleMenuIsMateriaColorBanned(u32 handicap, s32 color) {
    s32 banned = 0;

    switch (handicap) {
    case HANDICAP_NO_MAGIC_MATERIA:
        if (color == MATERIA_COLOR_MAGIC) {
            banned = 1;
        }
        break;
    case HANDICAP_NO_SUMMON_MATERIA:
        if (color == MATERIA_COLOR_SUMMON) {
            banned = 1;
        }
        break;
    case HANDICAP_NO_SUPPORT_MATERIA:
        if (color == MATERIA_COLOR_SUPPORT) {
            banned = 1;
        }
        break;
    case HANDICAP_NO_INDEPENDENT_MATERIA:
        if (color == MATERIA_COLOR_INDEPENDENT) {
            banned = 1;
        }
        break;
    case HANDICAP_NO_COMMAND_MATERIA:
        if (color == MATERIA_COLOR_COMMAND) {
            banned = 1;
        }
        break;
    case HANDICAP_NO_MATERIA:
        banned = 1;
        break;
    }
    return banned;
}

void BattleMenuStripRestrictedMateria(s32 charId, s32 handicap) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if (Savemap.party[charId].materia_weapon[i] != -1 &&
            BattleMenuIsMateriaColorBanned(handicap,
                                           SysMenuGetMateriaColorByType(Savemap.party[charId].materia_weapon[i]))) {
            Savemap.party[charId].materia_weapon[i] = -1;
        }
        if (Savemap.party[charId].materia_armor[i] != -1 &&
            BattleMenuIsMateriaColorBanned(handicap,
                                           SysMenuGetMateriaColorByType(Savemap.party[charId].materia_armor[i]))) {
            Savemap.party[charId].materia_armor[i] = -1;
        }
    }
}

// Called before the next fight: adds the points of the last reel and applies its handicap, to the savemap where
// it can. The ones that change values derived from the equipment are applied again for every round so far.
void BattleHandicapApply(void) {
    u8* const savedPoints = &Savemap.memory_bank_1[BANK1_BATTLE_POINTS];
    s32 round;
    s32 points;
    s32 handicap;
    s32 charId;
    s32 slot;
    s32 i;

    round = g_HandicapRound - 1;
    points = savedPoints[0] + (savedPoints[1] << 8) + (savedPoints[2] << 16) + (savedPoints[3] << 24);
    points += HANDICAP_POINTS(HANDICAP_SYMBOL(round, 1));
    savedPoints[0] = points;
    savedPoints[1] = points >> 8;
    savedPoints[2] = points >> 16;
    savedPoints[3] = points >> 24;
    handicap = HANDICAP_ID(HANDICAP_SYMBOL(round, 1));
    charId = BattleMenuGetLastActivePartyId();
    slot = BattleMenuGetLastActivePartyIndex();
    g_BattleStartFXFlags = 0;
    switch (handicap) {
    case HANDICAP_NO_MAGIC_MATERIA:
    case HANDICAP_NO_SUMMON_MATERIA:
    case HANDICAP_NO_SUPPORT_MATERIA:
    case HANDICAP_NO_INDEPENDENT_MATERIA:
    case HANDICAP_NO_COMMAND_MATERIA:
    case HANDICAP_NO_MATERIA:
        BattleMenuStripRestrictedMateria(charId, handicap);
        g_BattleMenuTables[slot].command.column = 0;
        g_BattleMenuTables[slot].command.row = 0;
        break;
    case HANDICAP_NO_ACCESSORY:
        Savemap.party[charId].accessory = 0xFF;
        break;
    case HANDICAP_HALF_DEXTERITY:
        Savemap.party[charId].dexterity >>= 1;
        break;
    case HANDICAP_TIME_DAMAGE:
        Savemap.party[charId].curHP -= SysGetHoursFromSeconds(Savemap.time) * 30;
        break;
    case HANDICAP_LEVEL_DOWN_5:
        Savemap.party[charId].level -= 5;
        break;
    case HANDICAP_LEVEL_DOWN_10:
        Savemap.party[charId].level -= 10;
        break;
    case HANDICAP_HALF_HP:
        Savemap.party[charId].hp_base >>= 1;
        break;
    case HANDICAP_HALF_MP:
        Savemap.party[charId].mp_base >>= 1;
        break;
    case HANDICAP_HALF_HP_MP:
        Savemap.party[charId].hp_base >>= 1;
        Savemap.party[charId].mp_base >>= 1;
        break;
    case HANDICAP_ZERO_MP:
        Savemap.party[charId].curMP = 0;
        break;
    case HANDICAP_HP_RESTORED:
        g_BattleStartFXFlags |= START_FX_RESTORE_HP;
        break;
    case HANDICAP_SMALL:
        g_BattleStartFXFlags |= START_FX_SMALL;
        break;
    case HANDICAP_POISON:
        g_BattleStartFXFlags |= START_FX_POISON;
        break;
    case HANDICAP_FROG:
        g_BattleStartFXFlags |= START_FX_FROG;
        break;
    }
    if (Savemap.party[charId].level > 100 || Savemap.party[charId].level == 0) {
        Savemap.party[charId].level = 1;
    }
    if (Savemap.party[charId].curHP > 9999 || Savemap.party[charId].curHP == 0) {
        Savemap.party[charId].curHP = 1;
    }
    SysInitPlayerStatFromEquip(slot);
    SysInitPlayerStatFromMateria((u8)slot);
    for (i = 0; i < g_HandicapRound; i++) {
        handicap = HANDICAP_ID(HANDICAP_SYMBOL(i, 1));
        switch (handicap) {
        case HANDICAP_ATTACK_ONLY:
            g_BattleStartFXFlags |= START_FX_ATTACK_ONLY;
            break;
        case HANDICAP_HALF_DEFENCE:
            g_ActiveCharacters[slot].physDefence >>= 1;
            break;
        case HANDICAP_HALF_ATTACK:
            g_ActiveCharacters[slot].physAttack >>= 1;
            break;
        case HANDICAP_HALF_ATTACK_PERCENT:
            g_ActiveCharacters[slot].weapon.attackPercent >>= 1;
            break;
        }
    }
    g_BattleShownHp[slot] = g_ActiveCharacters[slot].hp << 8;
    g_BattleShownMp[slot] = g_ActiveCharacters[slot].mp << 8;
    g_BattleMenuTables[slot].command.column = 0;
    g_BattleMenuTables[slot].command.row = 0;
}

s32 BattleOtherPartyPromptAnswerWidth(void) { return SysGetSingleStringWidth(g_OtherPartyPromptTexts[1]); }

void BattleMenuDrawOtherPartyPrompt(void) {
    SysMenuDrawString(16, 8, g_OtherPartyPromptTexts[0], 7);
    SysMenuDrawString(44, 28, g_OtherPartyPromptTexts[1], 7);
    SysMenuDrawString(BattleOtherPartyPromptAnswerWidth() + 76, 28, g_OtherPartyPromptTexts[2], 7);
}
