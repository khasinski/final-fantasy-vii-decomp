//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"

void BattleMenuSetListClip(OT_TYPE* ot, s16 id);

s32 g_BattleAllUsesLeft = 0;
s32 g_BattleQuadUsesLeft = 0;
s16 g_AtbBarPulseColor = 0;
s16 g_AtbBarPulseStep = 4;
s16 g_ActiveCharsHPMPInited = 0;
u8 g_BattleLimitBarColors[8][3] = {
    {0, 0, 128}, {128, 0, 128}, {128}, {128, 64}, {128, 128}, {64, 128}, {0, 128}, {0, 128, 128},
};
u8 g_BattleTimesText[4] = {175, TEXT_END, 0, 0};
u8 g_BattleLimitTintHeights[4] = {24, 40, 56, 32};
s16 g_BattleStatusBlinkTimers[3];
u8 g_BattleHpBarModes[12];
u8 g_BattleMpBarModes[12];
TILE g_BattleLimitTintTiles[2];
s32 g_BattleShownHp[NUM_PARTY];
s32 g_BattleShownMp[NUM_PARTY];
s32 g_BattleHpBarValue[10];
s32 g_BattleMpBarValue[10];
s32 g_BattleHpBarFill[10];
s32 g_BattleMpBarFill[10];

static void BattleMenuDrawPartyHpMpBars(OT_TYPE* ot, s16 slot) {
    MenuHpMpBar bar;
    ActiveCharacterData* unit;

    bar.x = 144;
    bar.y = slot * 16 + 16;
    bar.w = 60;
    bar.h = 1;
    bar.barValue = g_BattleHpBarValue[slot] >> 8;
    bar.fillValue = g_BattleHpBarFill[slot] >> 8;
    unit = &g_ActiveCharacters[slot];
    bar.max = unit->maxHp;
    bar.barMode = g_BattleHpBarModes[slot];
    bar.r = 0;
    bar.g = 128;
    bar.b = 255;
    BattleDrawHpMpBar(ot, &bar);
    bar.x = 207;
    bar.y = slot * 16 + 16;
    bar.w = 32;
    bar.h = 1;
    bar.barValue = g_BattleMpBarValue[slot] >> 8;
    bar.fillValue = g_BattleMpBarFill[slot] >> 8;
    bar.max = unit->maxMp;
    bar.barMode = g_BattleMpBarModes[slot];
    bar.r = 0;
    bar.g = 255;
    bar.b = 128;
    BattleDrawHpMpBar(ot, &bar);
}

// Runs on every VSync: a full bar takes 240 of them to run empty.
void BattleMenuUpdateHpMpBars(void) {
    ActiveCharacterData* units = g_ActiveCharacters;
    s16 i;
    s32 hp;
    s32 mp;

    if (!g_ActiveCharsHPMPInited) {
        for (i = 0; i < NUM_PARTY; i++) {
            g_BattleShownHp[i] = units[i].hp << 8;
            g_BattleShownMp[i] = units[i].mp << 8;
        }
        g_ActiveCharsHPMPInited = 1;
    }

    // colour of the full time gauge
    g_AtbBarPulseColor += g_AtbBarPulseStep;
    if (g_AtbBarPulseColor > 176) {
        g_AtbBarPulseStep = -g_AtbBarPulseStep;
    }
    if (g_AtbBarPulseColor < 0) {
        g_AtbBarPulseColor = 0;
        g_AtbBarPulseStep = -g_AtbBarPulseStep;
    }

    for (i = 0; i < NUM_PARTY; i++) {
        // BUG: looks at the first three characters of the savemap, not at the party
        if (Savemap.party[i].char_id != CHAR_EMPTY) {
            hp = units[i].hp << 8;
            if (g_BattleShownHp[i] > hp) {
                g_BattleShownHp[i] -= (units[i].maxHp << 8) / 240;
                if (g_BattleShownHp[i] < hp) {
                    g_BattleShownHp[i] = units[i].hp << 8;
                }
                g_BattleHpBarValue[i] = hp;
                g_BattleHpBarFill[i] = g_BattleShownHp[i];
                g_BattleHpBarModes[i] = 2;
            } else if (g_BattleShownHp[i] < hp) {
                g_BattleShownHp[i] += (units[i].maxHp << 8) / 240;
                if (g_BattleShownHp[i] > hp) {
                    g_BattleShownHp[i] = units[i].hp << 8;
                }
                g_BattleHpBarValue[i] = g_BattleShownHp[i];
                g_BattleHpBarFill[i] = hp;
                g_BattleHpBarModes[i] = 1;
            } else {
                g_BattleHpBarValue[i] = hp;
                g_BattleHpBarFill[i] = hp;
                g_BattleHpBarModes[i] = 0;
            }

            mp = units[i].mp << 8;
            if (g_BattleShownMp[i] > mp) {
                g_BattleShownMp[i] -= (units[i].maxMp << 8) / 240;
                if (g_BattleShownMp[i] < mp) {
                    g_BattleShownMp[i] = units[i].mp << 8;
                }
                g_BattleMpBarValue[i] = mp;
                g_BattleMpBarFill[i] = g_BattleShownMp[i];
                g_BattleMpBarModes[i] = 2;
            } else if (g_BattleShownMp[i] < mp) {
                g_BattleShownMp[i] += (units[i].maxMp << 8) / 240;
                if (g_BattleShownMp[i] > mp) {
                    g_BattleShownMp[i] = units[i].mp << 8;
                }
                g_BattleMpBarValue[i] = g_BattleShownMp[i];
                g_BattleMpBarFill[i] = mp;
                g_BattleMpBarModes[i] = 1;
            } else {
                g_BattleMpBarFill[i] = mp;
                g_BattleMpBarValue[i] = mp;
                g_BattleMpBarModes[i] = 0;
            }
        }
    }
}

// The party's names, gauges, HP and MP. A list that covers them hides them, and Square brings them out again.
void BattleMenuDrawStatus(OT_TYPE* ot) {
    s16 i;
    s32 targetable;
    ActiveCharacterData* units = g_ActiveCharacters;
    u8 r, g, b;

    g_BattleStatusBlinkTimers[0] = (g_BattleStatusBlinkTimers[0] + 1) & 0x3F;
    g_BattleStatusBlinkTimers[1] = (g_BattleStatusBlinkTimers[1] - 1) & 0x3F;
    g_BattleStatusBlinkTimers[2] = (g_BattleStatusBlinkTimers[2] + 2) & 0x3F;
    if (g_BattleAtbPaused) {
        BattleDrawTexturedRect(ot, 279, 3, 96, 8, 24, 5, 1);
    } else {
        BattleDrawTexturedRect(ot, 279, 3, 112, 0, 24, 5, 1);
    }
    BattleDrawTexturedRect(ot, 6, 3, 128, 16, 26, 5, 1);
    BattleDrawTexturedRect(ot, 210, 3, 96, 0, 16, 5, 1);
    BattleDrawTexturedRect(ot, 241, 3, 56, 32, 38, 5, 1);
    BattleDrawTexturedRect(ot, 93, 3, 56, 8, 38, 5, 1);
    if ((BattleMenuWidgetGetState(WIDGET_ITEM) == WIDGET_STATE_OPEN ||
         BattleMenuWidgetGetState(WIDGET_MAGIC) == WIDGET_STATE_OPEN ||
         BattleMenuWidgetGetState(WIDGET_SUMMON) == WIDGET_STATE_OPEN) &&
        !(g_Pad0Keys & PAD_SQUARE)) {
        return;
    }
    BattleSetDrawMode(ot, 0, 1, MENU_TPAGE(2), NULL);
    for (i = 0; i < NUM_PARTY; i++) {
        if (Savemap.partyID[i] == CHAR_EMPTY) {
            continue;
        }
        targetable = g_BattleTargetMask & (1 << i);
        BattleMenuDrawPartyHpMpBars(ot, i);
        BattleSetDrawMode(ot, 0, 1, MENU_TPAGE(2), NULL);
        BattleSetTextLength(8);
        if (BattleMenuWidgetGetState(WIDGET_COMMAND) == WIDGET_STATE_OPEN && g_BattleMenuPartySlot == i &&
            BattleMenuWidgetGetState(WIDGET_LIMIT) != WIDGET_STATE_OPEN) {
            BattleDrawString(ot, 14, i * 16 + 8, Savemap.party[Savemap.partyID[i]].name,
                             ((g_BattleMenuFrameCount >> 3) & 1) ? TEXT_GREY : TEXT_WHITE);
        } else {
            BattleDrawString(ot, 14, i * 16 + 8, Savemap.party[Savemap.partyID[i]].name,
                             targetable ? TEXT_WHITE : TEXT_RED);
        }
        if (units[i].atbGauge == ATB_FULL) {
            if (BattleMenuWidgetGetState(WIDGET_COMMAND) == WIDGET_STATE_OPEN && g_BattleMenuPartySlot == i) {
                BattleDrawProgressBar(ot, 282, i * 16 + 10, units[i].atbGauge >> 11, 6, g_AtbBarPulseColor,
                                      g_AtbBarPulseColor / 2, 0);
            } else {
                BattleDrawProgressBar(ot, 282, i * 16 + 10, units[i].atbGauge >> 11, 6, 128, 128, 32);
            }
        } else {
            BattleDrawProgressBar(ot, 282, i * 16 + 10, units[i].atbGauge >> 11, 6, 16, 128, 64);
        }
        BattleDrawTexturedRect(ot, 279, i * 16 + 9, 16, 0, 40, 8, 1);
        r = g_BattleLimitBarColors[(g_BattleMenuFrameCount >> 1) & 7][0];
        g = g_BattleLimitBarColors[(g_BattleMenuFrameCount >> 1) & 7][1];
        b = g_BattleLimitBarColors[(g_BattleMenuFrameCount >> 1) & 7][2];
        if ((g_BattleData.limitReadyMask >> i) & 1) {
            BattleDrawProgressBar(ot, 244, i * 16 + 10, units[i].limitGauge >> 11, 6, r, g, b);
        } else {
            BattleDrawProgressBar(ot, 244, i * 16 + 10, units[i].limitGauge >> 11, 6, 128, 32, 80);
        }
        BattleDrawTexturedRect(ot, 241, i * 16 + 9, 16, 0, 40, 8, 1);
        BattleDrawTexturedRect(ot, 95, i * 16 + 8, 160, 16, 38, 12, 1);
        if (targetable) {
            BattleDrawDigitsWithoutLeadingZeroes(ot, 144, i * 16 + 8, g_BattleShownHp[i] >> 8, 4,
                                                 g_BattleShownHp[i] >> 8 > units[i].maxHp / 4 ? TEXT_WHITE
                                                                                              : TEXT_YELLOW);
        } else {
            BattleDrawDigitsWithoutLeadingZeroes(ot, 144, i * 16 + 8, g_BattleShownHp[i] >> 8, 4, TEXT_RED);
        }
        BattleDrawTexturedRect(ot, 172, i * 16 + 8, 216, 0, 4, 8, 1);
        BattleDrawDigitsWithoutLeadingZeroes(ot, 176, i * 16 + 8, units[i].maxHp, 4,
                                             targetable ? TEXT_WHITE : TEXT_RED);
        if (targetable) {
            BattleDrawDigitsWithoutLeadingZeroes(ot, 210, i * 16 + 8, g_BattleShownMp[i] >> 8, 3,
                                                 g_BattleShownMp[i] >> 8 > units[i].maxMp / 4 ? TEXT_WHITE
                                                                                              : TEXT_YELLOW);
        } else {
            BattleDrawDigitsWithoutLeadingZeroes(ot, 210, i * 16 + 8, g_BattleShownMp[i] >> 8, 3, TEXT_RED);
        }
        BattleDrawTexturedRect(ot, 231, i * 16 + 8, 216, 0, 4, 8, 1);
        BattleSetDrawMode(ot, 0, 1, MENU_TPAGE(1), NULL);
    }
}

#define COMMAND_AT(row) units[g_BattleMenuPartySlot].commandMenu[column * 4 + (row)]

#define COMMAND_COLOR(row)                                                                                             \
    ((COMMAND_AT(row).menuOptionFlags & (MENU_OPTION_EMPTY | MENU_OPTION_DISABLED)) ? TEXT_GREY : TEXT_WHITE)

void BattleMenuDrawCommands(OT_TYPE* ot, MenuTable* tables) {
    s32 column;
    ActiveCharacterData* units = g_ActiveCharacters;

    BattleSetTextLength(8);
    if (BattleMenuWidgetGetState(WIDGET_ITEM) != WIDGET_STATE_OPEN &&
        BattleMenuWidgetGetState(WIDGET_MAGIC) != WIDGET_STATE_OPEN) {
        for (column = 0; column < (u16)units[g_BattleMenuPartySlot].numCommandColumns; column++) {
            if (COMMAND_AT(0).id == CMD_LIMIT) {
                BattleDrawString(ot, column * 44 + 6, 5, SysKernGetString(STRING_COMMAND, CMD_LIMIT),
                                 g_BattleMenuFrameCount & 7);
            } else {
                BattleDrawString(ot, column * 44 + 6, 5, SysKernGetString(STRING_COMMAND, COMMAND_AT(0).id),
                                 COMMAND_COLOR(0));
            }
            BattleDrawString(ot, column * 44 + 6, 17, SysKernGetString(STRING_COMMAND, COMMAND_AT(1).id),
                             COMMAND_COLOR(1));
            BattleDrawString(ot, column * 44 + 6, 29, SysKernGetString(STRING_COMMAND, COMMAND_AT(2).id),
                             COMMAND_COLOR(2));
            BattleDrawString(ot, column * 44 + 6, 41, SysKernGetString(STRING_COMMAND, COMMAND_AT(3).id),
                             COMMAND_COLOR(3));
        }
    }
}

void BattleMenuDrawItems(OT_TYPE* ot) {
    MenuScrollbar bar; // filled, but not drawn
    s16 first;
    s16 i;
    s32 rows;
    BattleItemEntry* items = g_BattleItemList;
    s16 scrollY;
    MenuTable* table;

    rows = 3;
    table = &g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ITEM];
    bar.visibleRows = 3;
    bar.totalRows = 256;
    bar.topRow = table->rowOffset;
    setRECT(&bar.track, 307, 3, 10, 50);
    scrollY = table->scrollAnimY * 4;
    first = table->rowOffset * 2;
    if (scrollY != 0) {
        rows = 4;
    }
    for (i = 0; i < rows; i++) {
        if (items[i * 2 + first].id != ITEM_NONE) {
            BattleDraw8widthFont(ot, 128, scrollY + (s16)(i * 16 + 8), g_BattleTimesText, TEXT_WHITE);
            BattleDrawDigitsWithoutLeadingZeroes(ot, 134, scrollY + (s16)(i * 16 + 8), items[i * 2 + first].count, 2,
                                                 TEXT_WHITE);
        }
        if (items[i * 2 + first + 1].id != ITEM_NONE) {
            BattleDraw8widthFont(ot, 282, scrollY + (s16)(i * 16 + 8), g_BattleTimesText, TEXT_WHITE);
            BattleDrawDigitsWithoutLeadingZeroes(ot, 288, scrollY + (s16)(i * 16 + 8), items[i * 2 + first + 1].count,
                                                 2, TEXT_WHITE);
        }
    }
    BattleSetDrawMode(ot, 0, 1, MENU_TPAGE(1), NULL);
    BattleSetTextLength(10);
    for (i = 0; i < rows; i++) {
        if (items[i * 2 + first + 1].id != ITEM_NONE) {
            BattleDrawString(ot, 178, scrollY + (s16)(i * 16 + 6),
                             SysKernGetString(STRING_ITEM, items[i * 2 + first + 1].id), TEXT_WHITE);
        }
        if (items[i * 2 + first].id != ITEM_NONE) {
            BattleDrawString(ot, 24, scrollY + (s16)(i * 16 + 6),
                             SysKernGetString(STRING_ITEM, items[i * 2 + first].id), TEXT_WHITE);
        }
    }
    BattleMenuSetListClip(ot, WIDGET_ITEM);
}

void BattleMenuDrawLimits(OT_TYPE* ot) {
    RECT texWindow;
    u8* limitIds = g_ActiveCharacters[g_BattleMenuLimitSlot].limits.limitId;
    s16 i;

    BattleSetTextLength(16);
    for (i = 0; i < g_BattleLimitCount; i++) {
        BattleDrawString(ot, 8, i * 15 + 9, SysKernGetString(STRING_LIMIT, limitIds[i]), TEXT_WHITE);
    }
    BattleDrawTexturedRect(ot, 5, 3, 56, 32, 38, 5, 1);
    BattleDrawTexturedRect(ot, 46, 3, 128, 120, 40, 5, 1);
    SetTile(&g_BattleLimitTintTiles[g_DbIndex]);
    SetSemiTrans(&g_BattleLimitTintTiles[g_DbIndex], 1);
    setXY0(&g_BattleLimitTintTiles[g_DbIndex], 3, 3);
    setWH(&g_BattleLimitTintTiles[g_DbIndex], 114, g_BattleLimitTintHeights[g_BattleLimitCount - 1] - 6);
    setRGB0(&g_BattleLimitTintTiles[g_DbIndex], 144, 0, 0);
    AddPrim(ot, &g_BattleLimitTintTiles[g_DbIndex]);
    setRECT(&texWindow, 0, 0, 256, 256);
    BattleSetDrawMode(ot, 0, 1, MENU_TPAGE(1), &texWindow);
}

void BattleMenuDrawMagic(OT_TYPE* ot) {
    MenuScrollbar bar;
    s16 i;
    s16 first;
    s16 scrollY;
    s32 index;
    s16 rows;
    MenuTable* table;
    ActiveCharacterData* units;
    MagicRecord* spells;

    units = g_ActiveCharacters;
    table = &g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_MAGIC];
    spells = g_ActiveCharacters[g_BattleMenuPartySlot].enabledMagic;
    bar.visibleRows = 3;
    bar.totalRows = 21;
    bar.topRow = table->rowOffset;
    setRECT(&bar.track, 238, 3, 10, 50);
    BattleDrawScrollbar(ot, &bar);
    scrollY = table->scrollAnimY * 4;
    first = table->rowOffset * 3;
    index = table->column + table->row * 3 + table->rowOffset * 3;
    BattleSetTextLength(8);
    rows = 3;
    if (scrollY != 0) {
        rows = 4;
    }
    for (i = 0; i < rows; i++) {
        if (spells[i * 3 + first].id != SPELL_NONE) {
            BattleDrawString(ot, 24, scrollY + (s16)(i * 16 + 6),
                             SysKernGetString(STRING_MAGIC, spells[i * 3 + first].id),
                             units[g_BattleMenuPartySlot].mp >= spells[i * 3 + first].mpCost ? TEXT_WHITE : TEXT_GREY);
        }
        if (spells[i * 3 + first + 1].id != SPELL_NONE) {
            BattleDrawString(
                ot, 102, scrollY + (s16)(i * 16 + 6), SysKernGetString(STRING_MAGIC, spells[i * 3 + first + 1].id),
                units[g_BattleMenuPartySlot].mp >= spells[i * 3 + first + 1].mpCost ? TEXT_WHITE : TEXT_GREY);
        }
        if (spells[i * 3 + first + 2].id != SPELL_NONE) {
            BattleDrawString(
                ot, 180, scrollY + (s16)(i * 16 + 6), SysKernGetString(STRING_MAGIC, spells[i * 3 + first + 2].id),
                units[g_BattleMenuPartySlot].mp >= spells[i * 3 + first + 2].mpCost ? TEXT_WHITE : TEXT_GREY);
        }
    }
    for (i = 0; i < rows; i++) {
        if (spells[i * 3 + first].id != SPELL_NONE &&
            (spells[i * 3 + first].menuOptionFlags & MENU_OPTION_MULTI_TARGET)) {
            BattleDrawTexturedRect(ot, 68, scrollY + (s16)(i * 16 + 8), 128, 8, 8, 8, 2);
        }
        if (spells[i * 3 + first + 1].id != SPELL_NONE &&
            (spells[i * 3 + first + 1].menuOptionFlags & MENU_OPTION_MULTI_TARGET)) {
            BattleDrawTexturedRect(ot, 146, scrollY + (s16)(i * 16 + 8), 128, 8, 8, 8, 2);
        }
        if (spells[i * 3 + first + 2].id != SPELL_NONE &&
            (spells[i * 3 + first + 2].menuOptionFlags & MENU_OPTION_MULTI_TARGET)) {
            BattleDrawTexturedRect(ot, 224, scrollY + (s16)(i * 16 + 8), 128, 8, 8, 8, 2);
        }
    }
    BattleDrawTexturedRect(ot, 259, 5, 0, 32, 54, 12, 1);
    if (spells[index].id != SPELL_NONE) {
        BattleDrawDigitsWithoutLeadingZeroes(ot, 264, 24, spells[index].mpCost, 3, TEXT_WHITE);
    }
    BattleDrawDigitsWithoutLeadingZeroes(ot, 289, 24, g_ActiveCharacters[g_BattleMenuPartySlot].mp, 3, TEXT_WHITE);
    BattleDrawTexturedRect(ot, 285, 24, 216, 0, 4, 8, 1);
    BattleMenuSetListClip(ot, WIDGET_MAGIC);
}

void BattleMenuDrawSummons(OT_TYPE* ot) {
    MenuScrollbar bar;
    s16 i;
    s16 first;
    s16 scrollY;
    s16 index;
    s32 rows;
    MenuTable* table;
    ActiveCharacterData* units;
    MagicRecord* summons;

    units = g_ActiveCharacters;
    table = &g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_SUMMON];
    summons = &g_ActiveCharacters[g_BattleMenuPartySlot].enabledMagic[SUMMON_START];
    bar.visibleRows = 3;
    bar.totalRows = 10;
    bar.topRow = table->rowOffset;
    setRECT(&bar.track, 238, 3, 10, 50);
    BattleDrawScrollbar(ot, &bar);
    scrollY = table->scrollAnimY * 4;
    first = table->rowOffset * 2;
    BattleDrawString(ot, 287, 38, SysKernGetString(STRING_BATTLE_MESSAGE, BATTLE_TEXT_USES_LEFT), TEXT_WHITE);
    BattleSetTextLength(9);
    rows = 3;
    if (scrollY != 0) {
        rows = 4;
    }
    for (i = 0; i < rows; i++) {
        if (summons[i * 2 + first].id != SPELL_NONE) {
            BattleDrawString(ot, 24, scrollY + (s16)(i * 16 + 6),
                             SysKernGetString(STRING_SUMMON, summons[i * 2 + first].id),
                             (units[g_BattleMenuPartySlot].mp >= summons[i * 2 + first].mpCost &&
                              summons[i * 2 + first].usesLeft != 0)
                                 ? TEXT_WHITE
                                 : TEXT_GREY);
        }
        if (summons[i * 2 + first + 1].id != SPELL_NONE) {
            BattleDrawString(ot, 144, scrollY + (s16)(i * 16 + 6),
                             SysKernGetString(STRING_SUMMON, summons[i * 2 + first + 1].id),
                             (units[g_BattleMenuPartySlot].mp >= summons[i * 2 + first + 1].mpCost &&
                              summons[i * 2 + first + 1].usesLeft != 0)
                                 ? TEXT_WHITE
                                 : TEXT_GREY);
        }
    }
    BattleSetDrawMode(ot, 0, 1, FONT_TPAGE(FONT_TPAGE_X), NULL);
    index = table->column + table->row * 2 + table->rowOffset * 2;
    BattleDrawTexturedRect(ot, 259, 5, 0, 32, 54, 12, 1);
    if (summons[index].id != SPELL_NONE) {
        BattleDrawDigitsWithoutLeadingZeroes(ot, 264, 24, summons[index].mpCost, 3, TEXT_WHITE);
    }
    BattleDrawDigitsWithoutLeadingZeroes(ot, 289, 24, g_ActiveCharacters[g_BattleMenuPartySlot].mp, 3, TEXT_WHITE);
    BattleDrawTexturedRect(ot, 285, 24, 216, 0, 4, 8, 1);
    BattleDrawDigitsWithoutLeadingZeroes(ot, 263, 40, summons[index].usesLeft, 2, TEXT_WHITE);
    BattleMenuSetListClip(ot, WIDGET_SUMMON);
}

void BattleMenuDrawEnemySkills(OT_TYPE* ot) { BattleSetTextLength(8); }

void BattleMenuDrawTargetCount(OT_TYPE* ot) {
    s32 color;
    s32 uses;

    BattleSetTextLength(8);
    switch (g_BattleTargetCountKind) {
    case TARGET_COUNT_ALL:
        color = g_BattleAllUsesLeft ? TEXT_WHITE : TEXT_GREY;
        BattleDrawString(ot, 8, 6, SysKernGetString(STRING_BATTLE_MESSAGE, BATTLE_TEXT_CAST_ONCE), TEXT_WHITE);
        BattleDrawString(ot, 8, 18, SysKernGetString(STRING_BATTLE_MESSAGE, BATTLE_TEXT_CAST_ALL), color);
        BattleDrawString(ot, 84, 18, SysKernGetString(STRING_BATTLE_MESSAGE, BATTLE_TEXT_USES_LEFT), color);
        BattleDrawDigitsWithoutLeadingZeroes(ot, 68, 20, g_BattleAllUsesLeft, 2, color);
        break;
    case TARGET_COUNT_QUAD:
        BattleDrawString(ot, 8, 8, SysKernGetString(STRING_BATTLE_MESSAGE, BATTLE_TEXT_CAST_ONCE), TEXT_WHITE);
        BattleDrawString(ot, 8, 20, SysKernGetString(STRING_BATTLE_MESSAGE, BATTLE_TEXT_CAST_QUAD), TEXT_WHITE);
        BattleDrawString(ot, 64, 20, SysKernGetString(STRING_BATTLE_MESSAGE, BATTLE_TEXT_USES_LEFT), TEXT_WHITE);
        BattleDrawDigitsWithoutLeadingZeroes(ot, 80, 20, g_BattleQuadUsesLeft, 2, TEXT_WHITE);
        BattleDrawTexturedRect(ot, 96, 20, 120, 8, 8, 8, 7);
        break;
    case TARGET_COUNT_ALL_QUAD:
        BattleDrawString(ot, 8, 8, SysKernGetString(STRING_BATTLE_MESSAGE, BATTLE_TEXT_CAST_ONCE), TEXT_WHITE);
        BattleDrawString(ot, 8, 20, SysKernGetString(STRING_BATTLE_MESSAGE, BATTLE_TEXT_CAST_ALL), TEXT_WHITE);
        BattleDrawString(ot, 8, 32, SysKernGetString(STRING_BATTLE_MESSAGE, BATTLE_TEXT_CAST_QUAD), TEXT_WHITE);
        BattleDrawString(ot, 8, 44, SysKernGetString(STRING_BATTLE_MESSAGE, BATTLE_TEXT_CAST_ALL_QUAD), TEXT_WHITE);
        BattleDrawString(ot, 64, 20, SysKernGetString(STRING_BATTLE_MESSAGE, BATTLE_TEXT_USES_LEFT), TEXT_WHITE);
        BattleDrawString(ot, 64, 32, SysKernGetString(STRING_BATTLE_MESSAGE, BATTLE_TEXT_USES_LEFT), TEXT_WHITE);
        BattleDrawString(ot, 64, 44, SysKernGetString(STRING_BATTLE_MESSAGE, BATTLE_TEXT_USES_LEFT), TEXT_WHITE);
        BattleDrawDigitsWithoutLeadingZeroes(ot, 80, 20, g_BattleAllUsesLeft, 2, TEXT_WHITE);
        BattleDrawDigitsWithoutLeadingZeroes(ot, 80, 32, g_BattleQuadUsesLeft, 2, TEXT_WHITE);
        uses = g_BattleAllUsesLeft;
        if (g_BattleQuadUsesLeft < uses) {
            uses = g_BattleQuadUsesLeft;
        }
        BattleDrawDigitsWithoutLeadingZeroes(ot, 80, 44, uses, 2, TEXT_WHITE);
        BattleDrawTexturedRect(ot, 96, 20, 120, 8, 8, 8, 7);
        BattleDrawTexturedRect(ot, 96, 32, 120, 8, 8, 8, 7);
        BattleDrawTexturedRect(ot, 96, 44, 120, 8, 8, 8, 7);
        break;
    }
}

void BattleMenuDrawTargetStatus(OT_TYPE* ot) {
    MenuHpMpBar bar;
    ActiveCharacterData* units = g_ActiveCharacters;
    s16 i;
    s16 targetable;
    s32 nameTargetable;

    BattleSetTextLength(6);
    for (i = 0; i < NUM_PARTY; i++) {
        // BUG: looks at the first three characters of the savemap, not at the party
        if (Savemap.party[i].char_id != CHAR_EMPTY) {
            nameTargetable = g_BattleTargetMask & (1 << i);
            BattleDrawString(ot, 8, i * 16 + 8, Savemap.party[Savemap.partyID[i]].name,
                             nameTargetable ? TEXT_WHITE : TEXT_RED);
        }
    }
    BattleDrawTexturedRect(ot, 6, 3, 128, 16, 26, 5, 1);
    switch (g_BattleTargetStatusKind) {
    case TARGET_STATUS_HP:
        BattleDrawTexturedRect(ot, 95, 3, 80, 0, 16, 5, 1);
        break;
    case TARGET_STATUS_MP:
        BattleDrawTexturedRect(ot, 109, 3, 96, 0, 16, 5, 1);
        break;
    }
    for (i = 0; i < NUM_PARTY; i++) {
        // BUG: looks at the first three characters of the savemap, not at the party
        if (Savemap.party[i].char_id != CHAR_EMPTY) {
            targetable = g_BattleTargetMask & (1 << i);
            switch (g_BattleTargetStatusKind) {
            case TARGET_STATUS_HP:
                if (targetable) {
                    BattleDrawDigitsWithoutLeadingZeroes(ot, 91, i * 16 + 10, g_BattleShownHp[i] >> 8, 4,
                                                         g_BattleShownHp[i] >> 8 > units[i].maxHp / 4 ? TEXT_WHITE
                                                                                                      : TEXT_YELLOW);
                } else {
                    BattleDrawDigitsWithoutLeadingZeroes(ot, 91, i * 16 + 10, g_BattleShownHp[i] >> 8, 4, TEXT_RED);
                }
                BattleDrawTexturedRect(ot, 119, i * 16 + 10, 216, 0, 4, 8, 1);
                BattleDrawDigitsWithoutLeadingZeroes(ot, 123, i * 16 + 10, units[i].maxHp, 4,
                                                     targetable ? TEXT_WHITE : TEXT_RED);
                bar.x = 91;
                bar.y = i * 16 + 18;
                bar.w = 60;
                bar.h = 1;
                bar.barValue = g_BattleHpBarValue[i] >> 8;
                bar.fillValue = g_BattleHpBarFill[i] >> 8;
                bar.max = units[i].maxHp;
                bar.barMode = g_BattleHpBarModes[i];
                bar.r = 0;
                bar.g = 128;
                bar.b = 255;
                BattleDrawHpMpBar(ot, &bar);
                break;
            case TARGET_STATUS_MP:
                if (targetable) {
                    BattleDrawDigitsWithoutLeadingZeroes(ot, 105, i * 16 + 10, g_BattleShownMp[i] >> 8, 3,
                                                         g_BattleShownMp[i] >> 8 > units[i].maxMp / 4 ? TEXT_WHITE
                                                                                                      : TEXT_YELLOW);
                } else {
                    BattleDrawDigitsWithoutLeadingZeroes(ot, 105, i * 16 + 10, g_BattleShownMp[i] >> 8, 3, TEXT_RED);
                }
                BattleDrawTexturedRect(ot, 126, i * 16 + 10, 216, 0, 4, 8, 1);
                BattleDrawDigitsWithoutLeadingZeroes(ot, 123, i * 16 + 10, units[i].maxMp, 4,
                                                     targetable ? TEXT_WHITE : TEXT_RED);
                bar.x = 105;
                bar.y = i * 16 + 18;
                bar.w = 46;
                bar.h = 1;
                bar.barValue = g_BattleMpBarValue[i] >> 8;
                bar.fillValue = g_BattleMpBarFill[i] >> 8;
                bar.max = units[i].maxMp;
                bar.barMode = g_BattleMpBarModes[i];
                bar.r = 0;
                bar.g = 255;
                bar.b = 128;
                BattleDrawHpMpBar(ot, &bar);
                break;
            }
        }
    }
}

void BattleMenuDrawManipulate(OT_TYPE* ot) {
    MenuScrollbar bar;
    s16 i;
    s32 topRow;
    s16 scrollY;
    s16 visibleRows;
    s32 rows;
    BattleManipulateAttack* attacks;
    MenuTable* table = &g_BattleMenuTables[0][BATTLE_TABLE_MANIPULATE];

    bar.visibleRows = 3;
    bar.totalRows = 128;
    bar.topRow = table->rowOffset;
    setRECT(&bar.track, 238, 3, 10, 50);
    BattleDrawScrollbar(ot, &bar);
    scrollY = table->scrollAnimY * 4;
    topRow = table->rowOffset;
    BattleSetTextLength(9);
    attacks = g_BattleManipulateAttacks;
    visibleRows = scrollY != 0 ? 4 : 3;
    for (i = 0; rows = visibleRows, i < rows; i++) {
        BattleDrawString(ot, 24, scrollY + (s16)(i * 16 + 6),
                         SysKernGetString(STRING_ENEMY_ATTACK, attacks[i * 2 + (s16)(topRow * 2)].attackIndex),
                         TEXT_WHITE);
        BattleDrawString(ot, 144, scrollY + (s16)(i * 16 + 6),
                         SysKernGetString(STRING_ENEMY_ATTACK, attacks[i * 2 + (s16)(topRow * 2) + 1].attackIndex),
                         TEXT_WHITE);
    }
    BattleSetDrawMode(ot, 0, 1, FONT_TPAGE(FONT_TPAGE_X), NULL);
    BattleMenuSetListClip(ot, WIDGET_MANIPULATE);
}

// unused
static void BattleMenuDrawNoop(void) {}
