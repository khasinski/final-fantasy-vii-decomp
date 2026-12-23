//! PSYQ=3.6 CC1=2.7.2 COMM=true
// Damage formulas of the retail release.
#include "battle/battle_private.h"

#define ABSORB_MP 1
#define ABSORB_HP 2

s32 BattleApplyStatMult(s32 unitSlot, s32 value, s32 statIndex);

void BattleApplyDefaultAbsorbEffect(void) {
    s32 damagedKind = ABSORB_HP;
    s32 kinds;

    if (g_CurrentAction->damageFlags & DAMAGE_MP) {
        damagedKind = ABSORB_MP;
    }
    kinds = g_CurrentAction->attackFlags & ATTACK_DRAIN_SAME ? 0 : ABSORB_MP | ABSORB_HP;

    BattleAddPendingAbsorb(g_CurrentAction->sourceSlot, g_CurrentAction->targetSlot, g_CurrentAction->tmpDamage,
                           damagedKind | kinds);
}

void BattleHitFormulaInit(void) {
    s32 count;
    s32 next;
    u32 i;

    count = 0;
    i = 0;
    next = 0;
    for (; i < 30; i++) {
        if (count < 16) {
            if (i == next) {
                g_BattleHitFormulaOffs[count] = i;
                count++;
            }
            if (g_BattleHitFormulaOpcodeStream[i] == HIT_OPCODE_DELIM) {
                next = i + 1;
            }
        }
    }
}

void BattleDmgFormulaRun(void) {
    BattleFormula fnDamageFormula = g_BattleDmgFormulaJmpTbl[g_CurrentAction->dmgFormulaId];
    s32 i = g_BattleHitFormulaOffs[g_CurrentAction->hitFormulaId];
    s32 op;

    while ((op = g_BattleHitFormulaOpcodeStream[i++]) != HIT_OPCODE_DELIM) {
        g_BattleHitFormulaJmpTbl[op]();
    }

    if (g_CurrentAction->power && (fnDamageFormula != NULL)) {
        BattleApplyActionEffect(EFFECT_PHASE_BEFORE_FORMULA);
        fnDamageFormula();
        BattleApplyActionEffect(EFFECT_PHASE_AFTER_FORMULA);
    }
}

void BattleSetFormulaAndBaseDmg(void) {
    // Effects of the damage formulas A0-A9
    static const u8 specialFormulaEffectIds[] = {
        ACTION_EFFECT_STATUS_COUNT,
        ACTION_EFFECT_NEAR_DEATH,
        ACTION_EFFECT_KO_ALLIES,
        ACTION_EFFECT_TARGET_LEVEL,
        ACTION_EFFECT_POWER_FROM_HP,
        ACTION_EFFECT_POWER_FROM_MP,
        ACTION_EFFECT_POWER_FROM_AP,
        ACTION_EFFECT_POWER_FROM_KILLS,
        ACTION_EFFECT_POWER_FROM_LIMIT,
        ACTION_EFFECT_REVIVE_PARTY,
        0,
        0,
    };

    s32 formulaIds = g_CurrentAction->formulaIds;
    s32 attack;
    u8 flags;

    // high nibble = hit-roll script (g_BattleHitFormulaOffs index)
    // low nibble = damage formula (g_BattleDmgFormulaJmpTbl index)
    g_CurrentAction->hitFormulaId = (formulaIds & 0xF0) >> 4;
    g_CurrentAction->dmgFormulaId = formulaIds & 0xF;

    // These flags are indexed by the hitFormulaId, but they affect the damage formula and attack properties
    flags = g_BattleFormulaModifierFlagsTable[g_CurrentAction->hitFormulaId];

    // Use physical even for magical attacks
    if (flags & FORMULA_MODIFIER_FORCE_PHYSICAL) {
        g_CurrentAction->attackFlags &= ~ATTACK_MAGICAL;
    }

    // Use the second half of the damage formula table
    if (flags & FORMULA_MODIFIER_CUSTOM_DMG) {
        g_CurrentAction->dmgFormulaId |= 0x10;
    }

    // Use the physical damage formula with a special effect
    if (flags & FORMULA_MODIFIER_SPECIAL_EFFECT) {
        g_CurrentAction->effectId = specialFormulaEffectIds[g_CurrentAction->dmgFormulaId];
        g_CurrentAction->dmgFormulaId = 1;
    }

    if (g_CurrentAction->attackFlags & ATTACK_MAGICAL) {
        attack = g_BattleState.combatant[g_CurrentAction->actorSlot].magAttack;
        g_CurrentAction->attackStat = BattleApplyStatMult(g_CurrentAction->actorSlot, attack, STAT_MULT_MAG_ATTACK);
    } else {
        attack = g_BattleState.combatant[g_CurrentAction->actorSlot].physAttack;
        g_CurrentAction->attackStat = BattleApplyStatMult(g_CurrentAction->actorSlot, attack, STAT_MULT_PHYS_ATTACK);
    }
}

s32 BattleApplyBarrierModifier(s32 damage) {
    if (g_CurrentAction->attackFlags & ATTACK_MAGICAL) {
        if (g_CurrentAction->targetStatus & STATUS_M_BARRIER) {
            g_CurrentAction->hitFlags |= ACTION_M_BARRIER;
        }
    } else if (g_CurrentAction->targetStatus & STATUS_BARRIER) {
        g_CurrentAction->hitFlags |= ACTION_BARRIER;
    }

    if (g_CurrentAction->hitFlags & (ACTION_BARRIER | ACTION_M_BARRIER)) {
        damage = damage / 2;
    }
    if (g_CurrentAction->powerBonusPercent != 0) {
        damage += (damage * g_CurrentAction->powerBonusPercent) / 100;
    }

    return damage;
}

// Hitting several targets drops the damage to 2/3, unless fullDamage is set or the target is
// random. Quadra Magic halves it instead
s32 BattleApplySplitModifier(s32 damage, s32 fullDamage) {
    if (fullDamage == 0) {
        if ((g_CurrentAction->targetCount < 2) || (g_CurrentAction->targetFlags & TARGET_RANDOM)) {
            fullDamage = 1;
        }
    }

    if (g_CurrentAction->quadraHitsLeft != 0) {
        damage >>= 1;
    } else if (fullDamage == 0) {
        damage = (damage * 2) / 3;
    }

    return damage;
}

// Reduces damage by 30% if the target is afflicted by sadness
// Returns the reduced damage
s32 BattleApplySadnessDamageReduction(s32 damage) {
    if (g_CurrentAction->targetStatus & STATUS_SADNESS) {
        damage -= (damage * 3) / 10;
    }
    return damage;
}

// Random variance: scale value by (4096 - 255 + rnd) / 4096 in 4.12 fixed point (rnd = 0..255),
// i.e. 93.8%..100%, then clamp the result to a minimum of 1
s32 BattleApplyRndModifier(s32 value) {
    value = (value * (SysGetRandomByteFromTable() + 4096 - 255)) >> 12;
    if (value == 0) {
        value = 1;
    }
    return value;
}

void BattleSetTmpDmgNone(void) { g_CurrentAction->hitFlags |= ACTION_NO_DAMAGE; }

void BattleSetTmpDmgAsPhysical(void) {
    s32 stat;
    s32 level;
    s32 target;
    s32 raw;
    s32 damage;
    s32 halve;
    s32 sumTerm;
    s32 mulTerm;
    s32 isBackRow;

    if (!(g_CurrentAction->attackFlags & ATTACK_NO_SURE_CRITICAL)) {
        g_CurrentAction->damageFlags |= DAMAGE_CRITICAL;
    }
    stat = g_CurrentAction->attackStat;
    level = g_CurrentAction->characterLevel;
    mulTerm = (level * stat) / 32;
    sumTerm = (level + stat) / 32;
    raw = ((mulTerm * sumTerm) + stat) * (MAX_DEFENCE - g_CurrentAction->targetDefense) * g_CurrentAction->power;
    damage = raw / 8192;
    if (g_CurrentAction->damageFlags & DAMAGE_CRITICAL) {
        damage *= 2;
    }
    if (g_CurrentAction->attackerStatus & STATUS_BERSERK) {
        damage *= 3;
        damage >>= 1;
    }
    isBackRow = g_BattleState.combatant[g_CurrentAction->targetSlot].stateFlags & UNIT_BACK_ROW;
    halve = isBackRow != 0;
    if ((g_CurrentAction->targetFlags & TARGET_SHORT_RANGE) || (g_CurrentAction->cmdIndex == CMD_ENEMY_ATTACK)) {
        if (g_BattleState.combatant[g_CurrentAction->actorSlot].stateFlags & UNIT_BACK_ROW) {
            halve = 1;
        }
    } else {
        halve = 0;
    }
    if (halve) {
        damage = damage / 2;
    }
    target = g_CurrentAction->targetSlot;
    if (g_BattleState.combatant[target].stateFlags & UNIT_DEFENDING) {
        damage = damage / 2;
    }
    if (g_CurrentAction->facingFlags & FACING_BACK_ATTACK) {
        damage = damage * g_BattleState.combatant[target].backDamageMult >> 3;
    }
    if (g_CurrentAction->attackerStatus & STATUS_FROG) {
        damage >>= 2;
    }
    damage = BattleApplyBarrierModifier(BattleApplySplitModifier(BattleApplySadnessDamageReduction(damage), 0));
    if (g_CurrentAction->attackerStatus & STATUS_SMALL) {
        damage = 0;
    }
    g_CurrentAction->tmpDamage = BattleApplyRndModifier(damage);
}

void BattleSetTmpDmgAsMagical(void) {
    s32 base;
    s32 raw;
    s32 alwaysMultiTarget;

    base = (g_CurrentAction->attackStat + g_CurrentAction->characterLevel) * 6;
    raw = base * (MAX_DEFENCE - g_CurrentAction->targetDefense) * g_CurrentAction->power;
    // Attacks that can only hit every target (no single/multi toggle) skip the 2/3 split-damage penalty
    alwaysMultiTarget =
        (g_CurrentAction->targetFlags & (TARGET_MULTIPLE_DEFAULT | TARGET_TOGGLE_MULTIPLE)) == TARGET_MULTIPLE_DEFAULT;
    g_CurrentAction->tmpDamage = BattleApplyRndModifier(BattleApplyBarrierModifier(
        BattleApplySplitModifier(BattleApplySadnessDamageReduction(raw / 8192), alwaysMultiTarget)));
}

// damage = power/32 of the target's current HP, or MP for MP-targeting attacks
void BattleSetTmpDmgFromCurrent(void) {
    s32 damage;

    if (g_CurrentAction->attackFlags & ATTACK_DAMAGES_HP) {
        damage = g_BattleState.combatant[g_CurrentAction->targetSlot].curHP;
    } else {
        damage = g_BattleState.combatant[g_CurrentAction->targetSlot].curMP;
    }

    damage = damage * g_CurrentAction->power / 32;
    if (g_CurrentAction->quadraHitsLeft) {
        damage >>= 1;
    }
    g_CurrentAction->tmpDamage = damage;
}

// damage = power/32 of the target's max HP, or MP for MP-targeting attacks
void BattleSetTmpDmgFromMax(void) {
    s32 damage;

    if (g_CurrentAction->attackFlags & ATTACK_DAMAGES_HP) {
        damage = g_BattleState.combatant[g_CurrentAction->targetSlot].maxHP;
    } else {
        damage = g_BattleState.combatant[g_CurrentAction->targetSlot].maxMP;
    }

    damage = damage * g_CurrentAction->power / 32;
    if (g_CurrentAction->quadraHitsLeft) {
        damage >>= 1;
    }
    g_CurrentAction->tmpDamage = damage;
}

void BattleSetTmpDmgAsCure(void) {
    s32 base = g_CurrentAction->attackStat + g_CurrentAction->characterLevel;
    s32 term1 = base * 3;
    s32 term2 = g_CurrentAction->power * 11;
    s32 damage = (term2 + term1) * 2;
    g_CurrentAction->tmpDamage =
        BattleApplyRndModifier(BattleApplyBarrierModifier(BattleApplySplitModifier(damage, 0)));
}

void BattleSetTmpDmgAsFixed(void) { g_CurrentAction->tmpDamage = g_CurrentAction->power * 20; }

// Item attack damage formula.
void BattleSetTmpDmgAsItem(void) {
    s32 value = g_CurrentAction->power * (MAX_DEFENCE - g_CurrentAction->targetDefense);
    g_CurrentAction->tmpDamage = BattleApplyRndModifier(value / 32);
}

void BattleSetTmpDmgAsFullCure(void) {
    if (g_CurrentAction->affinityFlags & AFFINITY_ABSORB) {
        g_CurrentAction->affinityFlags = AFFINITY_DEATH;
    } else {
        g_CurrentAction->affinityFlags = AFFINITY_FULL_CURE;
    }
}

void BattleSetTmpDmgAsThrow(void) {
    g_CurrentAction->attackStat = g_CurrentAction->throwAttackPower * 2;
    BattleSetTmpDmgAsPhysical();
}

void BattleSetTmpDmgAsCoin(void) {
    s32 divisor = SysCountActiveBits(g_CurrentAction->allowedTargetsMask);
    s32 result = 0;
    if (divisor != 0) {
        result = (g_CurrentAction->power + (divisor - 1)) / divisor;
    }
    g_CurrentAction->tmpDamage = result;
}

// White Wind heals as much as the caster's HP
void BattleSetTmpDmgAsCurrentHp(void) {
    g_CurrentAction->tmpDamage = g_BattleWork.turn[g_CurrentAction->actorSlot].prevHP;
}

void BattleSetTmpDmgAsMaxHpMinusCurrentHp(void) {
    s32 unitSlot = g_CurrentAction->actorSlot;
    g_CurrentAction->tmpDamage = g_BattleState.combatant[unitSlot].maxHP - g_BattleWork.turn[unitSlot].prevHP;
}

void BattleLowerFunc12(void) {}

void BattleLowerFunc13(void) {}

void BattleLowerFunc14(void) {}

void BattleLowerFunc15(void) {}

void BattleLowerFunc16(void) {}

void BattleLowerFunc17(void) {}

// Cait Sith's Dice: 100 * pips * the most dice with the same number
void BattleSetTmpDmgAsDice(void) {
    s32 i;
    s32 j;
    s32 numDice;
    s32 dieValue;
    s32 dieValues[8];
    s32 diceSum;
    s32 repeat;
    s32 maxRepeat;

    numDice = g_CurrentAction->characterLevel / 10;
    if (numDice < 2) {
        numDice = 2;
    }
    if (numDice > 6) {
        numDice = 6;
    }

    for (i = 0; i < 4; i++) {
        g_BattleData.caitSithRolls[i] = 0xFF;
    }

    diceSum = 0;
    for (i = 0; i < numDice; i++) {
        dieValue = SysGetRandomByteRange(6);
        dieValues[i] = dieValue;
        diceSum += dieValue + 1;
        if (i & 1) {
            g_BattleData.caitSithRolls[i / 2] = dieValue << 4 | g_BattleData.caitSithRolls[i / 2] & 0xF;
        } else {
            g_BattleData.caitSithRolls[i / 2] = dieValue | 0xF0;
        }
        SysIncSeedForRandom();
    }

    maxRepeat = 0;
    for (i = 0; i < 6; i++) {
        repeat = 0;
        for (j = 0; j < numDice; j++) {
            if (dieValues[j] == i) {
                repeat++;
            }
        }
        if (maxRepeat < repeat) {
            maxRepeat = repeat;
        }
    }

    diceSum *= 100 * maxRepeat;
    g_CurrentAction->tmpDamage = diceSum;
}
