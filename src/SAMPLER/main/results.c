//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "main/main_private.h"
#include "main/sysmenu.h"

// Total exp at which each member reaches the next level
s32 g_LevelUpExp[NUM_PARTY] = {8000, 6000, 8000};

// Counts the exp up towards its new total. Returns 0 when every member is done
s32 SysResultsExpUpdate(void) {
    s32 counting = 0;
    s32 i;
    s32* gained;
    u16 prev;

    for (i = 0; i < NUM_PARTY; i++) {
        gained = g_ResultsExpGained;
        if (g_ResultsExpCounted[i] < (g_ResultsExpGained[i] << 8)) {
            prev = g_ResultsExpFraction[i];
            g_ResultsExpFraction[i] = prev + g_LevelUpExp[i] * 2;
            if (g_ResultsExpFraction[i] < prev) {
                g_ResultsExpCounted[i] += (g_LevelUpExp[i] << 8) / 62;
                if ((gained[i] << 8) < g_ResultsExpCounted[i]) {
                    g_ResultsExpCounted[i] = g_ResultsExpGained[i] << 8;
                }
            }
            g_BattleRewards.levels[i].xp = g_ResultsExpStart[i] + (g_ResultsExpCounted[i] >> 8);
            if (g_LevelUpExp[i] < g_BattleRewards.levels[i].xp) {
                g_BattleRewards.levels[i].xp = g_LevelUpExp[i];
            }
            g_BattleRewards.levels[i].xpNextLevel = g_LevelUpExp[i] - g_BattleRewards.levels[i].xp;
            g_BattleRewards.levels[i].levelProgressBar =
                g_BattleRewards.levels[i].xp * LEVEL_BAR_WIDTH / g_LevelUpExp[i];
            counting = 1;
        }
    }
    return counting;
}

// Puts the items the player took in the inventory
void SysAddBattleEarnedItems(void) {
    s32 i;
    s32 j;
    s32 freeSlot;
    s16 id;
    u16 quantity;

    for (i = 0; i < LEN(g_BattleRewards.items); i++) {
        if (g_BattleRewards.items[i].taken == 0) {
            continue;
        }
        id = g_BattleRewards.items[i].id;
        if (id == -1) {
            continue;
        }
        freeSlot = -1;
        quantity = g_BattleRewards.items[i].quantity;
        for (j = 0; j < MAX_INVENTORY_COUNT; j++) {
            if (INV_ID(Savemap.inventory[j]) == id) {
                quantity += INV_COUNT(Savemap.inventory[j]);
                if (quantity > MAX_INVENTORY_STACK) {
                    quantity = MAX_INVENTORY_STACK;
                }
                Savemap.inventory[j] = id | INV_STACK(quantity);
                break;
            }
            if (Savemap.inventory[j] == INV_EMPTY && freeSlot == -1) {
                freeSlot = j;
            }
        }
        if (j == MAX_INVENTORY_COUNT && freeSlot != -1) {
            Savemap.inventory[freeSlot] = id | INV_STACK(quantity);
        }
    }
}
