//! PSYQ=3.6 CC1=2.7.2 COMM=true
// Hit formula of Manipulate.
#include "battle_work.h"

s32 BattleApplyStatMult(s32 unitSlot, s32 value, s32 statIndex);

void BattleRollManipulateHit(void) {
    s32 targetSlot = g_CurrentAction->targetSlot;
    s32 success = 0;
    u16 msgArgs[2];
    s32 chance;
    s32 i;

    // fails if a party member is already manipulating the target
    for (i = 0; i < NUM_PARTY; i++) {
        if (g_BattleWork.party[i].manipulatedSlot == targetSlot) {
            break;
        }
    }

    if (i == NUM_PARTY && targetSlot >= START_ENEMY && g_CurrentAction->actorSlot < NUM_PARTY &&
        g_BattleWork.party[g_CurrentAction->actorSlot].manipulatedSlot == 0 &&
        !(g_CurrentAction->targetStatus & STATUS_MANIPULATE) && g_BattleWork.turn[targetSlot].atbIncrement &&
        !(g_CurrentAction->affinityFlags & AFFINITY_NULLIFY)) {
        chance = 50 + g_CurrentAction->characterLevel - g_CurrentAction->targetLevel;
        if (chance < 0) {
            chance = 0;
        }

        // Mega-all adjustment: reduce accuracy if 2 or more enemies targetted
        if (g_CurrentAction->targetCount >= 2) {
            chance = (chance * 4) / 5;
        }

        if (g_CurrentAction->quadraHitsLeft) {
            chance = chance >> 1;
        }

        if (g_CurrentAction->affinityFlags & AFFINITY_SURE_HIT) {
            chance = 255;
        }

        if (g_BattleWork.turn[g_CurrentAction->actorSlot].accessoryEffectId == ACCESSORY_EFFECT_HYPNO_CROWN &&
            chance < 100) {
            chance = 100;
        }

        if (SysGetRandomByteRange(100) < chance) {
            success = 1;
        }
    }

    if (success) {
        msgArgs[0] = targetSlot;
        msgArgs[1] = 0xFFFF;

        if (g_BattleWork.turn[targetSlot].formationIndex != 0xFF) {
            msgArgs[1] = g_BattleWork.turn[targetSlot].formationIndex;
        }

        g_BattleWork.party[g_CurrentAction->actorSlot].manipulatedSlot = targetSlot;
        BattleAddStringToDisplay(g_CurrentAction->actorSlot, BATTLE_TEXT_MANIPULATED, 1, msgArgs);
        g_CurrentAction->endTextId = -1;
    } else {
        g_CurrentAction->hitFlags |= ACTION_MISS;
    }
}

void BattleUpperFunc03(void) {}

s32 BattleCalcDefPercent(s32 unitSlot) {
    s32 evade;

    if (unitSlot < START_ENEMY) {
        evade = g_BattleState.combatant[unitSlot].dexterity / 4 + g_BattleState.combatant[unitSlot].physEvade;
    } else {
        evade = g_BattleState.combatant[unitSlot].physEvade;
    }
    return BattleApplyStatMult(unitSlot, evade, STAT_MULT_PHYS_EVADE);
}
