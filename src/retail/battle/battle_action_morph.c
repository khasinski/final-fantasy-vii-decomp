//! PSYQ=3.6 CC1=2.7.2 COMM=true
// Commands made from a plain attack.
#include "battle_work.h"

void BattleSetDefaultTargetFlags(s32 targetFlags);

void BattleActionDeathblow(void) {
    g_CurrentAction->attackFlags &= ~ATTACK_NO_SURE_CRITICAL;
    g_CurrentAction->attackPercent /= 3;
}

void BattleActionMorph(void) { g_CurrentAction->power = 2; }

void BattleActionSetWeaponTargets(void) {
    BattleSetDefaultTargetFlags(g_BattleWork.setup[g_CurrentAction->actorSlot].targetFlags);
}

void BattleSetDefaultTargetFlags(s32 targetFlags) {
    if (g_CurrentAction->targetFlags == 0xFF) {
        g_CurrentAction->targetFlags = targetFlags;
    }
}

void BattleSetActionEffect(s32 effectId, s32 effectModifier) {
    g_CurrentAction->effectId = -1;
    if (effectId != 0xFF) {
        g_CurrentAction->effectId = effectId;
        g_CurrentAction->effectModifier = effectModifier;
        BattleApplyActionEffect(EFFECT_PHASE_SETUP);
    }
}

// change: chance / 4 in the low six bits, kind (inflict, cure, toggle, none) in the top two
void BattleSetActionStatusChange(u32 change, s32 statusMask) {
    u8 unused[8];
    BattleCurrentAction* act = g_CurrentAction;
    s32 kind = change >> 6;
    s32 chance;
    s32 mask;

    act->statusChanges[0] = 0;
    act->statusChanges[1] = 0;
    act->statusChanges[2] = 0;

    if (kind < 3) {
        chance = (change & 0x3F) * 4;
        mask = STATUS_IMPRISONED;
        if (statusMask < 0) {
            act->statusChanges[0] = mask;
            g_BattleWork.imprisonedType = statusMask & 3;
        } else {
            mask = statusMask;
            act->statusChangeChance = chance;
            act->statusChanges[kind] = mask;
        }
    }
}

void BattleReloadAttackData(void) { BattleActionLoadAttack(); }

// Quadra Magic repeats the action level + 3 times, at most 8
void BattleSetQuadraMagic(s32 level) {
    g_CurrentAction->quadraLevel = level;
    g_CurrentAction->quadraHitsLeft = level + 3;
    if (g_CurrentAction->quadraHitsLeft > 8) {
        g_CurrentAction->quadraHitsLeft = 8;
    }
}
