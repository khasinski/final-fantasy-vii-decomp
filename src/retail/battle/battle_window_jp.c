//! PSYQ=3.3 CC1=2.7.2 COMM=true
// Parts of the battle windows that only the Japanese releases have.
#include "battle/battle_private.h"

extern u8 g_BattleWideStatusNames[][12]; // Japanese International

void BattleMenuDrawStatusName(s32 y, s32 status) { SysMenuDraw8widthFont(176, y, g_BattleWideStatusNames[status], 3); }

void BattleMenuDrawCommands(BattleMenuTables* tables) {
    s32 column;
    s32 row;
    s32 index;
    s32 color;
    s32 id;
    s32 k;
    s32 x;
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

        for (row = 0; row < 4; row++) {
            index = column * 4 + row;
            id = units[g_BattleMenuPartySlot].commandMenu[index].id;
            if (id != 0xFF) {
                color =
                    (units[g_BattleMenuPartySlot].commandMenu[index].menuOptionFlags & MENU_OPTION_DISABLED) ? 0 : 7;
                if (id == CMD_LIMIT) {
                    // the letters of "Limit" cycle through the colours
                    name = SysKernGetString(TEXT_COMMAND, CMD_LIMIT, TEXT_NAME);
                    for (k = 0; k < 4; k++) {
                        s32 textX = left + 6;

                        SysMenuDrawSingleFontLetter((column ? textX + 8 : textX) + k * 8, row * 12 + 7, name[k],
                                                    ((g_BattleMenuFrameCount >> 1) - k) & 7);
                    }
                } else if (id == CMD_COIN) {
                    if (g_BattleMenuFrameCount & 0x40) {
                        name = SysKernGetString(TEXT_COMMAND, CMD_COIN, TEXT_NAME);
                        x = left + 6;
                        if (column) {
                            x = left + 14;
                        }
                        SysMenuDraw8widthFont(x, row * 12 + 7, name, color);
                    } else {
                        name = SysKernGetString(TEXT_COMMAND, CMD_THROW, TEXT_NAME);
                        x = left + 6;
                        if (column) {
                            x = left + 14;
                        }
                        SysMenuDraw8widthFont(x, row * 12 + 7, name, color);
                    }
                } else {
                    name = SysKernGetString(TEXT_COMMAND, id, TEXT_NAME);
                    x = left + 6;
                    if (column) {
                        x = left + 14;
                    }
                    SysMenuDraw8widthFont(x, row * 12 + 7, name, color);
                }
                if (units[g_BattleMenuPartySlot].commandMenu[index].menuOptionFlags & MENU_OPTION_MULTI_TARGET) {
                    SysMenuDrawTexturedRect(column * 44 + (column ? 46 : 38), row * 12 + 7, 128, 8, 8, 8, 2, 0);
                }
            }
        }
    }
}

// What the spell under the cursor costs, and how often it can still be cast on all targets or four times.
void BattleMenuDrawMpCost(s32 x, s32 y, s32 list) {
    MagicRecord* spells;
    s32 index;

    SysMenuDrawTexturedRect(x + 3, y, 0, 16, 40, 16, 1, 0);
    switch (list) {
    case 0:
        spells = &g_ActiveCharacters[g_BattleMenuPartySlot].enabledMagic[MAGIC_START];
        index = g_BattleMenuTables[g_BattleMenuPartySlot].magic.column +
                g_BattleMenuTables[g_BattleMenuPartySlot].magic.row * 3 +
                g_BattleMenuTables[g_BattleMenuPartySlot].magic.rowOffset * 3;
        if (spells[index].id != 0xFF && spells[index].quadraAttacksLeft) {
            SysMenuDrawTexturedRect(x + 11, y + 42, 120, 16, 8, 10, 7, 0);
        }
        break;
    case 1:
        spells = &g_ActiveCharacters[g_BattleMenuPartySlot].enabledMagic[SUMMON_START];
        index = g_BattleMenuTables[g_BattleMenuPartySlot].summon.column +
                g_BattleMenuTables[g_BattleMenuPartySlot].summon.row * 2 +
                g_BattleMenuTables[g_BattleMenuPartySlot].summon.rowOffset * 2;
        if (spells[index].id != 0xFF && spells[index].quadraAttacksLeft) {
            SysMenuDraw8widthFont(x + 3, y + 42, SysKernGetString(TEXT_COMMAND, 0, TEXT_NAME), 7);
        }
        break;
    case 2:
        spells = &g_ActiveCharacters[g_BattleMenuPartySlot].enabledMagic[ENEMY_SKILL_START];
        index = g_BattleMenuTables[g_BattleMenuPartySlot].enemySkill.column +
                g_BattleMenuTables[g_BattleMenuPartySlot].enemySkill.row * 2 +
                g_BattleMenuTables[g_BattleMenuPartySlot].enemySkill.rowOffset * 2;
        break;
    }
    if (spells[index].id != 0xFF) {
        if (list != 2) {
            if (spells[index].allAttacksLeft) {
                if (spells[index].allAttacksLeft != 0xFF) {
                    SysMenuDrawDigitsWithoutLeadingZeroes(x + 19, y + 30, spells[index].allAttacksLeft, 2, 7, 0);
                } else {
                    SysMenuDrawTexturedRect(x + 19, y + 30, 144, 96, 16, 8, 6, 0);
                }
                SysMenuDrawTexturedRect(x + 35, y + 30, 120, 8, 8, 8, 7, 0);
                SysMenuDrawTexturedRect(x + 11, y + 30, 112, 16, 8, 10, 7, 0);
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
