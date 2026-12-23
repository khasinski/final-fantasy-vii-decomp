//! PSYQ=3.6 CC1=2.7.2 COMM=true
// What the commands of the menu turn into.
#include "battle_work.h"

void BattleQueueMessage(s32 stringId);
u32 BattleCanChangeRow(void);
void BattleRemoveUnitReservedItem(s16 unitSlot, s16 itemId);
s32 BattlePickRandomThrowItem(void);

void BattleResolveMagicActionIndex(void) {
    g_CurrentAction->absoluteActionIndex = MAGIC_START + g_CurrentAction->relativeActionIndex;
}

void BattleResolveSummonActionIndex(void) {
    g_CurrentAction->absoluteActionIndex = SUMMON_START + g_CurrentAction->relativeActionIndex;
}

void BattleActionUseItem(void) {
    g_CurrentAction->absoluteActionIndex = g_CurrentAction->relativeActionIndex;
    g_CurrentAction->attackEffectId = g_CurrentAction->relativeActionIndex;
    BattleRemoveUnitReservedItem(g_CurrentAction->actorSlot, g_CurrentAction->absoluteActionIndex);
    if (!(g_CurrentAction->allowedTargetsMask & ALLY_TEAM_MASK)) {
        g_CurrentAction->animId = ANIM_USE_ITEM_ON_ENEMY;
    } else {
        g_CurrentAction->animId = ANIM_USE_ITEM;
    }
}

void BattleSetupThrowAction(void) {
    s32 id;
    s32 weapon;

    if (g_CurrentAction->relativeActionIndex == 0xFFFF) {
        g_CurrentAction->relativeActionIndex = BattlePickRandomThrowItem() & 0xFFFF;
    }
    id = g_CurrentAction->relativeActionIndex;
    if (id != 0xFFFF) {
        g_CurrentAction->absoluteActionIndex = id;
        g_CurrentAction->displayActionIndex = g_CurrentAction->relativeActionIndex;
        g_CurrentAction->attackEffectId = g_CurrentAction->relativeActionIndex - INV_TYPE_WEAPON_START;
        BattleRemoveUnitReservedItem(g_CurrentAction->actorSlot, g_CurrentAction->absoluteActionIndex);
        g_CurrentAction->power = 16;
        weapon = g_CurrentAction->attackEffectId;
        g_CurrentAction->throwAttackPower =
            g_WeaponTable[weapon].attack + g_ActiveCharacters[g_CurrentAction->actorSlot].strength;
        g_CurrentAction->impactEffectId = g_WeaponTable[weapon].impactEffect;
    } else {
        g_CurrentAction->animId = -1;
    }
}

void BattleSetupCoinThrowAction(void) {
    s32 cost = g_CurrentAction->relativeActionIndex * 10;
    s32 i;

    // no fixed amount: enough to kill the strongest enemy when split between all of them
    if (g_CurrentAction->relativeActionIndex == 0xFFFF) {
        s32 highestHp = 0;
        s32 numEnemies = 0;

        for (i = START_ENEMY; i < NUM_BATTLE_ACTOR; i++) {
            if (((g_BattleData.targetableMask & ENEMY_TEAM_MASK) >> i) & 1) {
                if (highestHp < g_BattleState.combatant[i].curHP) {
                    highestHp = g_BattleState.combatant[i].curHP;
                }
                numEnemies++;
            }
        }

        if (highestHp > 10000) {
            highestHp = 10000;
        }

        cost = highestHp * numEnemies * 10;
    }

    if (cost > 600000) {
        cost = 600000;
    }

    if (!(g_CurrentAction->actionFlags & ACTION_MIMED)) {
        if (Savemap.gil < cost) {
            cost = Savemap.gil;
        }
        Savemap.gil -= cost;
    }

    g_CurrentAction->relativeActionIndex = cost / 10;
    g_CurrentAction->power = cost / 10;
    g_CurrentAction->displayActionIndex = g_CurrentAction->relativeActionIndex;
}

void BattleResolveEnemySkillActionIndex(void) {
    g_CurrentAction->absoluteActionIndex = ENEMY_SKILL_START + g_CurrentAction->relativeActionIndex;
}

void BattleActionChangeRow(void) {
    s32 animId;

    g_CurrentAction->animId = -1;
    if (BattleCanChangeRow() != 0) {
        animId = ANIM_STEP_BACK;
        if (g_BattleState.combatant[g_CurrentAction->actorSlot].stateFlags & UNIT_BACK_ROW) {
            animId = ANIM_STEP_FORWARD;
        }
        g_CurrentAction->animId = animId;
        g_BattleState.combatant[g_CurrentAction->actorSlot].stateFlags ^= UNIT_BACK_ROW;
    }
}

void BattleActionType05(void) {}

// Limit Breaks from 0x60 are attacks of the kernel's table (Cait Sith's, Tifa's); the others come
// 7 per character in the order Cloud, Barret, Aerith, Tifa, Cid, Red XIII, Cait Sith and Vincent, Yuffie
void BattleResolveLimitActionIndex(void) {
    s32 unitSlot;
    s32 relativeActionIndex;

    unitSlot = g_CurrentAction->actorSlot;
    if (unitSlot >= START_ENEMY) {
        SysSetEngineErrorCode(BATTLE_ERROR_ENEMY_LIMIT, unitSlot);
        return;
    }
    relativeActionIndex = g_CurrentAction->relativeActionIndex;
    g_CurrentAction->absoluteActionIndex = relativeActionIndex;
    if (relativeActionIndex < ATTACK_ID_FAT_CHOCOBO) {
        g_CurrentAction->absoluteActionIndex = relativeActionIndex + LIMIT_START;
        g_BattleWork.party[unitSlot].limitBar = 0;
        g_BattleWork.party[unitSlot].limitCount++;
        if (!(g_BattleState.setupFlags & BATTLE_MODE_LIMIT_ONLY)) {
            BattleQueueEvent(EVENT_QUEUE_MAIN, unitSlot, MAIN_EVENT_RESET_LIMIT, 0);
        }
    }
}

// When an enemy attacks, rewrites the cmd index as the appropriate type
// based on the absolute index, and stores the relative index as the one to display
void BattleActionResolveEnemyAttack(void) {
    g_CurrentAction->absoluteActionIndex = g_BattleWork.attackIDs[g_CurrentAction->relativeActionIndex];
    if (g_CurrentAction->queuedCmdIndex == CMD_ENEMY_ATTACK) {
        // 256 is end of kernel attack list
        u16 bases[] = {MAGIC_START, SUMMON_START, ENEMY_SKILL_START, ENEMY_SKILL_END, 256};
        u8 cmds[] = {CMD_MAGIC, CMD_SUMMON, CMD_ENEMY_SKILL, CMD_LIMIT};
        u32 i;

        for (i = 0; i < LEN(bases) - 1; i++) {
            if (g_CurrentAction->absoluteActionIndex < bases[i + 1]) {
                g_CurrentAction->cmdIndex = cmds[i];
                g_CurrentAction->displayActionIndex = g_CurrentAction->absoluteActionIndex - bases[i];
                break;
            }
        }
    }
}

void BattleActionManipulate(void) {
    g_CurrentAction->statusChanges[0] = STATUS_MANIPULATE;
    g_CurrentAction->endTextId = BATTLE_TEXT_CANNOT_MANIPULATE;
}

void BattleActionShowMessage(void) { BattleQueueMessage(g_CurrentAction->relativeActionIndex); }

void BattleActionSelectTargets(void) { BattleSelectTargets(); }

void BattleActionTargetSelf(void) {
    g_CurrentAction->targetFlags = 0;
    g_CurrentAction->allowedTargetsMask = 1 << g_CurrentAction->actorSlot;
}
