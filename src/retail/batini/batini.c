//! PSYQ=3.3 CC1=2.7.2
// The first Japanese release drops broken inventory slots at the start of a battle.
#include "battle/battle.h"
#include "battle/battle_private.h"

#define ERROR_BAD_INVENTORY 0x27

// Builds the in-battle item list from the inventory: every
// inventory slot becomes one BattleItemEntry, with the target and restriction
// flags pulled from the item / weapon / armor / accessory table the id falls
// in. g_BattleItemMenuRowCount ends up as half the number of slots up to the last used one
// (at least 3) -- the row count the item widget scrolls over.
void BattleInitItemList(void) {
    BattleItemEntry* entry;
    s32 i;
    s32 last;
    s32 rows;
    s32 id;
    s32 count;
    s32 targetFlags;
    s32 flags;

    last = 0;
    for (i = 0; i < MAX_INVENTORY_COUNT; i++) {
        entry = &g_BattleItemList[i];
        id = Savemap.inventory[i];
        count = 0;
        targetFlags = 0;
        flags = BATTLE_ITEM_RESTRICT_MASK;
        if (id != 0xFFFF) {
            count = (u32)id >> 9;
            id &= 0x1FF;
            if (id >= INV_TYPE_ACCESSORY_END || count >= 100 || count == 0) {
                SysSetEngineErrorCode(ERROR_BAD_INVENTORY);
                Savemap.inventory[i] = 0xFFFF;
                continue;
            }
            if (id < INV_TYPE_ITEM_END) {
                flags = g_ItemTable[id].restrictionMask & BATTLE_ITEM_RESTRICT_MASK;
                targetFlags = g_ItemTable[id].targetFlags;
            } else if (id < INV_TYPE_WEAPON_END) {
                flags = g_WeaponTable[id - INV_TYPE_WEAPON_START].restrictionMask & BATTLE_ITEM_RESTRICT_MASK;
                targetFlags = g_WeaponTable[id - INV_TYPE_WEAPON_START].targetFlags;
            } else if (id < INV_TYPE_ARMOR_END) {
                flags = g_ArmorTable[id - INV_TYPE_ARMOR_START].restrictionMask & BATTLE_ITEM_RESTRICT_MASK;
                targetFlags = TARGET_ENABLE_SELECTION | TARGET_START_ENEMY_ROW;
            } else if (id < INV_TYPE_ACCESSORY_END) {
                flags = g_AccessoryTable[id - INV_TYPE_ACCESSORY_START].restrictionMask & BATTLE_ITEM_RESTRICT_MASK;
                targetFlags = TARGET_ENABLE_SELECTION | TARGET_START_ENEMY_ROW;
            }
            last = i + 1;
        }
        entry->id = id;
        entry->count = count;
        entry->targetFlags = targetFlags;
        entry->restrictionMask = flags;
    }
    rows = (last + 1) / 2;
    if (rows < 3) {
        rows = 3;
    }
    g_BattleItemMenuRowCount = rows;
}
