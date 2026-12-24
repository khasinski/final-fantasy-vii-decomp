//! PSYQ=3.3 CC1=2.6.3 COMM=true

#include "main/main_private.h"
#include "main/sysmenu.h"
#include "battle/battle.h"

#define MAX_TEXT 63

// Fixed length texts
typedef struct {
    u8* text;
    s32 length;
} TextTable;

u8 g_MagicNames[NUM_MAGICS][8];
u8 g_SummonNames[NUM_SUMMONS][10];
u8 g_EnemySkillNames[NUM_ENEMY_SKILLS][8];
u8 g_LimitNames[64][16]; // NUM_LIMITS limits, then the attacks of the enemies
u8 g_CommandNames[24][8];
u8 g_SummonAttackNames[NUM_SUMMONS][16];

// First AttackRecord of each kind
static const s32 s_AttackStart[] = {MAGIC_START, SUMMON_START, ENEMY_SKILL_START, LIMIT_START};

// First description of each string type
static const s16 s_DescriptionStart[] = {MAGIC_START, SUMMON_START, ENEMY_SKILL_START, LIMIT_START,
                                         NUM_ATTACKS, NUM_ATTACKS + MAX_INVENTORY_COUNT};

static u8 g_BattleTextBuffer[0x40];

// Submenu a spell or an item opens in battle, -1 for none
s32 SysKernGetConditionSubmenu(s32 type, s32 id) {
    s32 result = -1;

    switch (type) {
    case STRING_MAGIC:
    case STRING_SUMMON:
    case STRING_ENEMY_SKILL:
    case STRING_LIMIT:
        result = g_KernelData.attacks[id + s_AttackStart[type]].conditionSubmenu;
        break;
    case STRING_ITEM:
        result = g_KernelData.items[id].conditionSubmenu;
        break;
    }
    return result;
}

u8* SysKernGetDescription(s32 type, s32 id) {
    return g_BattleData.descriptionOffsets[s_DescriptionStart[type] + id] + g_BattleData.descriptions;
}

// Returns the 0xFF-terminated text number index of a StringType
u8* SysKernGetString(s32 type, s32 index) {
    TextTable tables[] = {
        {g_MagicNames[0], sizeof(g_MagicNames[0])},
        {g_SummonNames[0], sizeof(g_SummonNames[0])},
        {g_EnemySkillNames[0], sizeof(g_EnemySkillNames[0])},
        {g_LimitNames[0], sizeof(g_LimitNames[0])},
        {g_ItemNames[0], sizeof(g_ItemNames[0])},
        {g_CommandNames[0], sizeof(g_CommandNames[0])},
        {g_SummonAttackNames[0], sizeof(g_SummonAttackNames[0])},
    };
    s32 unused[2];
    u8* text;
    s32 length;
    s32 i;

    switch (type) {
    case STRING_ENEMY_ATTACK:
        return g_LimitNames[0] + (index + NUM_LIMITS) * sizeof(g_LimitNames[0]);
    case STRING_BATTLE_MESSAGE:
        if (index == BATTLE_TEXT_STOPPED) {
            length = 0;
            if (g_BattleMessageUnit < NUM_PARTY) {
                text = Savemap.party[g_BattleState.units[g_BattleMessageUnit].actorId].name;
            } else {
                text = SysKernGetString(STRING_ENEMY, g_BattleMessageUnit - NUM_PARTY);
            }
            for (i = 0; text[i] != TEXT_END && i < MAX_TEXT; i++) {
                g_BattleTextBuffer[length++] = text[i];
            }
            text = g_KernelBattleText.text + g_KernelBattleText.offsets[index];
            for (i = 0; text[i] != TEXT_END && i < MAX_TEXT; i++) {
                g_BattleTextBuffer[length++] = text[i];
            }
            g_BattleTextBuffer[length] = TEXT_END;
            return g_BattleTextBuffer;
        }
        return g_KernelBattleText.text + g_KernelBattleText.offsets[index];
    case STRING_ENEMY:
        return g_KernelData
            .enemies[g_BattleData.activeEncounter
                         .enemyModelIDs[g_BattleData.activeEncounter.formation[index].enemyTypeIndex]]
            .name;
    }
    return tables[type].text + index * tables[type].length;
}
