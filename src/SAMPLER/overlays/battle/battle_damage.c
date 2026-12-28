//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"

// This caller uses the byte result. battle.c declares a full register
// to avoid a second mask with the original compiler.
u8 SysGetRandomByteFromTable(void);

#define DAMAGE_POWER_UNIT 16
#define DEFENCE_SCALE 255
#define MAGIC_BASE_MULTIPLIER 6
#define MAGIC_POWER_MULTIPLIER 22
#define SPLIT_MAGIC_DAMAGE                                                                                             \
    ((g_BattleAttackInfo.targetFlags & TARGET_TOGGLE_MULTIPLE) && g_BattleAttackInfo.targetCount >= 2)

static s32 BattleGetNextEventQueueIndex(s32 idx);

static BattleCallbackEvent g_BattleCallbackEvent[NUM_EVENT_QUEUES][BATTLE_EVENT_QUEUE_SIZE];
static s32 g_BattleEventQueueReadIdx[NUM_EVENT_QUEUES];
static s32 g_BattleEventQueueWriteIdx[6];

// Random number from 1 to 100, but 100 only if all 16 random bits are set
static s32 BattleGetRndPercent(void) { return (((SysRandomTwoBytes() & 0xFFFF) * 99) / 0xFFFF) + 1; }

// Takes away 1/256 to 16/256 of a value
static s32 BattleApplyRndModifier(s32 value) { return value * ((SysGetRandomByteFromTable() >> 4) + 0xF0) / 256; }

static s32 BattleRollCriticalHit(s32 attacker, s32 target) {
    BattleUnit* attackerUnit = &g_BattleState.units[attacker];
    BattleUnit* targetUnit = &g_BattleState.units[target];
    s32 chance = attackerUnit->level - targetUnit->level + (u8)(attackerUnit->luck / 5);

    return chance >= BattleGetRndPercent();
}

s32 BattleRollPhysicalHit(s32 attacker, s32 target) {
    BattleUnit* attackerUnit = &g_BattleState.units[attacker];
    BattleUnit* targetUnit = &g_BattleState.units[target];
    s32 accuracy;
    s32 attackerEvade;
    s32 targetEvade;
    s32 chance;
    s32 roll;

    // A guaranteed physical hit skips both the accuracy and critical rolls.
    if ((g_BattleAttackInfo.affinity & AFFINITY_ALWAYS_HITS) || (targetUnit->status & UNIT_STOPPED)) {
        return 1;
    }
    accuracy = attackerUnit->accuracy + (attackerUnit->dexterity >> 2);
    if (attacker < START_ENEMY) {
        attackerEvade = attackerUnit->dexterity >> 2;
    } else {
        attackerEvade = attackerUnit->evade;
    }
    if (target < START_ENEMY) {
        targetEvade = targetUnit->dexterity >> 2;
    } else {
        targetEvade = targetUnit->evade;
    }
    chance = accuracy + attackerEvade - targetEvade;
    roll = BattleGetRndPercent();
    if (roll < chance && BattleRollCriticalHit(attacker, target)) {
        g_BattleHitFlags |= HIT_CRITICAL;
    }
    return roll < chance;
}

s32 BattleRollMagicalHit(s32 attacker, s32 target, s32 attackId) {
    s32 accuracy = g_KernelData.attacks[attackId].accuracy;
    s32 levelBonus = g_BattleState.units[attacker].level - g_BattleState.units[target].level / 2;
    // Magic consumes its roll even for a guaranteed hit.
    s32 roll = BattleGetRndPercent();

    if (g_BattleAttackInfo.affinity & AFFINITY_ALWAYS_HITS) {
        return 1;
    }
    if (attackId == ATTACK_ALWAYS_CRITICAL) {
        g_BattleHitFlags |= HIT_CRITICAL;
        return 1;
    }
    if (accuracy == ACCURACY_ALWAYS) {
        return 1;
    }
    return roll < accuracy + levelBonus;
}

s32 BattleCalcDamage(s32 attacker, s32 target, s32 power, s32 formula) {
    BattleUnit* attackerUnit = &g_BattleState.units[attacker];
    BattleUnit* targetUnit = &g_BattleState.units[target];
    s32 affinity = g_BattleAttackInfo.affinity;
    s32 damage;
    s32 defence;
    s32 base;

    switch (formula) {
    case FORMULA_PHYSICAL:
        base = (attackerUnit->level * attackerUnit->physAttack / 32) *
                   ((attackerUnit->level + attackerUnit->physAttack) / 32) +
               attackerUnit->physAttack;
        // Physical variance precedes row penalties. Magic splits before variance.
        damage = BattleApplyRndModifier(base * (DEFENCE_SCALE - targetUnit->physDefence) / DEFENCE_SCALE * power /
                                        DAMAGE_POWER_UNIT);
        if (attackerUnit->status & UNIT_BACK_ROW) {
            if (targetUnit->status & UNIT_BACK_ROW) {
                damage /= 3;
            } else {
                damage /= 2;
            }
        } else if (targetUnit->status & UNIT_BACK_ROW) {
            damage /= 2;
        }
        if (targetUnit->status & UNIT_DEFENDING) {
            damage /= 2;
        }
        if (g_BattleHitFlags & HIT_CRITICAL) {
            damage += damage * 2; // triple damage in SAMPLER
        }
        if (damage == 0) {
            damage = 1;
        }
        break;
    case FORMULA_MAGICAL:
        base = (attackerUnit->magAttack + attackerUnit->level) * MAGIC_BASE_MULTIPLIER;
        defence = (attackerUnit->magAttack >> 1) + DEFENCE_SCALE;
        defence -= targetUnit->magDefence;
        damage = base * defence / DEFENCE_SCALE * power / DAMAGE_POWER_UNIT;
        if (SPLIT_MAGIC_DAMAGE) {
            damage *= 2;
            damage /= 3;
        }
        damage = BattleApplyRndModifier(damage);
        break;
    case FORMULA_MAGICAL_POWER:
        base = (attackerUnit->magAttack + attackerUnit->level) * MAGIC_BASE_MULTIPLIER;
        damage = power * MAGIC_POWER_MULTIPLIER + base;
        if (SPLIT_MAGIC_DAMAGE) {
            damage *= 2;
            damage /= 3;
        }
        damage = BattleApplyRndModifier(damage);
        break;
    case FORMULA_FIXED:
        damage = power;
        break;
    case FORMULA_HALF_HP:
        damage = targetUnit->curHP >> 1;
        break;
    }
    // Only the first matching affinity applies, even for a combined mask.
    if (affinity & AFFINITY_DEATH) {
        s32 hitFlags = g_BattleHitFlags;

        damage = g_BattleState.units[target].curHP;
        hitFlags |= HIT_NO_NUMBER;
        hitFlags &= ~HIT_HEAL;
        g_BattleHitFlags = hitFlags;
        return damage;
    }
    if (affinity & AFFINITY_NULLIFY) {
        damage = 0;
    } else if (affinity & AFFINITY_ABSORB) {
        g_BattleHitFlags ^= HIT_HEAL;
    } else if (affinity & AFFINITY_HALF) {
        damage >>= 1;
    } else if (affinity & AFFINITY_DOUBLE) {
        damage <<= 1;
    }
    return damage;
}

// Adds the element of an attack to g_BattleAttackInfo.elements and returns the affinities of the
// target to it
s32 BattleGetAffinityMask(s32 unitSlot, s32 attackId) {
    s32 affinity = 0;
    s32 i;
    s32 j;
    u16 enemyId;
    u16 element;

    enemyId = g_BattleData.activeEncounter
                  .enemyModelIDs[g_BattleData.activeEncounter.formation[unitSlot - START_ENEMY].enemyTypeIndex];
    for (i = 0; i < 1; i++) {
        element = KERNEL_FIELD(attacks, attackId, element);
        if (element != 0xFFFF) {
            g_BattleAttackInfo.elements |= 1 << element;
            if (unitSlot >= START_ENEMY) {
                for (j = 0; j < 4; j++) {
                    if (KERNEL_FIELD(enemies, enemyId, affinityElements[j]) == element) {
                        affinity |= 1 << KERNEL_FIELD(enemies, enemyId, affinityTypes[j]);
                    }
                }
            }
        }
    }
    return affinity;
}

static s32 BattleGetNextEventQueueIndex(s32 idx) { return (idx + 1) & (BATTLE_EVENT_QUEUE_SIZE - 1); }

void BattleEventQueueInit(void) {
    s32 i;
    s32 j;

    for (i = 0; i < NUM_EVENT_QUEUES; i++) {
        for (j = 0; j < BATTLE_EVENT_QUEUE_SIZE; j++) {
            g_BattleCallbackEvent[i][j].unitSlot = 0xFF;
        }
        g_BattleEventQueueReadIdx[i] = 0;
        g_BattleEventQueueWriteIdx[i] = 0;
    }
}

void BattleQueueEvent(s32 queue, s32 unitSlot, s32 callbackId, s32 param) {
    s32 index = g_BattleEventQueueWriteIdx[queue];
    BattleCallbackEvent* event = &g_BattleCallbackEvent[queue][index];

    if (event->unitSlot != 0xFF) {
        return;
    }
    event->param = param;
    event->callbackId = callbackId;
    event->unitSlot = unitSlot;
    g_BattleEventQueueWriteIdx[queue] = BattleGetNextEventQueueIndex(index);
}

void BattleProcessEventQueue(s32 queue) {
    BattleCallbackEvent* event;
    s32 index;
    s32 unitSlot;

    index = g_BattleEventQueueReadIdx[queue];
    event = &g_BattleCallbackEvent[queue][index];
    while (event->unitSlot != 0xFF) {
        unitSlot = event->unitSlot;
        switch (queue) {
        case EVENT_QUEUE_VSYNC:
            switch (event->callbackId) {
            case VSYNC_EVENT_DIED:
                if (unitSlot < NUM_PARTY) {
                    BattleTurnOrderRemove(unitSlot);
                    BattleDisableLimitForPlayer(unitSlot);
                    g_BattleData.limitReadyMask &= ~g_UnitBits[unitSlot];
                    g_ActiveCharacters[unitSlot].limitGauge = 0;
                }
                break;
            case VSYNC_EVENT_RESET_LIMIT:
                if (unitSlot < NUM_PARTY) {
                    BattleDisableLimitForPlayer(unitSlot);
                    g_BattleData.limitReadyMask &= ~g_UnitBits[unitSlot];
                    g_ActiveCharacters[unitSlot].limitGauge = 0;
                }
                break;
            }
            break;
        case EVENT_QUEUE_FRAME:
            if (event->callbackId == FRAME_EVENT_ACTION_QUEUED) {
                g_BattleState.units[unitSlot].animId = ANIM_READY;
                g_BattleState.units[unitSlot].status |= UNIT_ACTION_QUEUED;
            }
            break;
        }
        event->unitSlot = 0xFF;
        index = BattleGetNextEventQueueIndex(index);
        event = &g_BattleCallbackEvent[queue][index];
        g_BattleEventQueueReadIdx[queue] = index;
    }
}
