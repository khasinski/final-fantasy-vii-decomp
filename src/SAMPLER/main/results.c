//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "main/main_private.h"
#include "main/sysmenu.h"

// Fixed display limits by party slot. BattleResultsMain already credited the full reward to the save.
s32 g_LevelUpExp[NUM_PARTY] = {8000, 6000, 8000};

// Starting at zero, the u16 clock first wraps after five updates at 8000 EXP and six at 6000. Each wrap adds
// 1/62 of the slot's limit in units of 1/256 EXP. A final update reports that all slots are done.
s32 SysResultsExpUpdate(void) {
    enum { EXP_STEPS = 62, EXP_FRACTION_BITS = 8 };
    s32 counting = 0;
    s32 slot;
    s32* gains;
    u16 previousTick;

    for (slot = 0; slot < NUM_PARTY; slot++) {
        // The extra pointer keeps the original registers for the clamp on the last step.
        gains = g_ResultsExpGained;
        if (g_ResultsExpCounted[slot] < (g_ResultsExpGained[slot] << EXP_FRACTION_BITS)) {
            previousTick = g_ResultsExpFraction[slot];
            g_ResultsExpFraction[slot] = previousTick + g_LevelUpExp[slot] * 2;
            if (g_ResultsExpFraction[slot] < previousTick) {
                g_ResultsExpCounted[slot] += (g_LevelUpExp[slot] << EXP_FRACTION_BITS) / EXP_STEPS;
                if ((gains[slot] << EXP_FRACTION_BITS) < g_ResultsExpCounted[slot]) {
                    g_ResultsExpCounted[slot] = g_ResultsExpGained[slot] << EXP_FRACTION_BITS;
                }
            }
            g_BattleRewards.levels[slot].xp =
                g_ResultsExpStart[slot] + (g_ResultsExpCounted[slot] >> EXP_FRACTION_BITS);
            if (g_LevelUpExp[slot] < g_BattleRewards.levels[slot].xp) {
                g_BattleRewards.levels[slot].xp = g_LevelUpExp[slot];
            }
            g_BattleRewards.levels[slot].xpNextLevel = g_LevelUpExp[slot] - g_BattleRewards.levels[slot].xp;
            g_BattleRewards.levels[slot].levelProgressBar =
                g_BattleRewards.levels[slot].xp * LEVEL_BAR_WIDTH / g_LevelUpExp[slot];
            counting = 1;
        }
    }
    return counting;
}

// Puts the items the player took in the inventory
void SysAddBattleEarnedItems(void) {
    s32 reward;
    s32 slot;
    s32 freeSlot;
    s16 id;
    u16 quantity;

    for (reward = 0; reward < LEN(g_BattleRewards.items); reward++) {
        if (g_BattleRewards.items[reward].taken == 0) {
            continue;
        }
        id = g_BattleRewards.items[reward].id;
        if (id == -1) {
            continue;
        }
        // Keep the first free slot in case no existing stack turns up later.
        freeSlot = -1;
        quantity = g_BattleRewards.items[reward].quantity;
        for (slot = 0; slot < MAX_INVENTORY_COUNT; slot++) {
            if (INV_ID(Savemap.inventory[slot]) == id) {
                quantity += INV_COUNT(Savemap.inventory[slot]);
                if (quantity > MAX_INVENTORY_STACK) {
                    quantity = MAX_INVENTORY_STACK;
                }
                Savemap.inventory[slot] = id | INV_STACK(quantity);
                break;
            }
            if (Savemap.inventory[slot] == INV_EMPTY && freeSlot == -1) {
                freeSlot = slot;
            }
        }
        if (slot == MAX_INVENTORY_COUNT && freeSlot != -1) {
            Savemap.inventory[freeSlot] = id | INV_STACK(quantity);
        }
    }
}
