//! PSYQ=3.3 CC1=2.7.2 COMM=true
// Execution of an action in the first Japanese release.
#include "battle/battle_private.h"

#define ABSORB_MP 1
#define ABSORB_HP 2

extern const s32 g_BattleOpposedStatuses[2][2];

void BattleDropUnreachableTargets(void);
void BattleApplyPendingAbsorb(s32 unitSlot, s32 isMp);
void BattleMainDmgCalculation(s32 sourceSlot, s32 targetSlot);
void BattleQueueMessage(s32 stringId);
void BattleLearnEnemySkill(void);
s32 BattleIsDamageNullified(s32);
void BattleQueueUnassignedResultDisplay(BattleQueueTargetEntry*);
void BattleApplyDefaultAbsorbEffect(void);
void BattleReloadAttackData(void);
s32 BattleIsOpposingTeams(s32 firstSlot, s32 secondSlot);
s32 BattleGetRndOpponentBit(s32 unitSlot);
void BattleQueueCurrentAction(s32 targetMask);
s32 BattleCheckActionBlocked(void);

void BattleActionExecute(void) {
    s32 i;

    g_BattlePassFlags = 0;

    if (g_CurrentAction->animId == -1) {
        return;
    }

    if (g_CurrentAction->failReasonTextId != -1) {
        BattleQueueFailedAction(g_CurrentAction->failReasonTextId);
        return;
    }

    if (g_CurrentAction->cmdIndex <= CMD_ENEMY_ATTACK && BattleCheckActionBlocked()) {
        return;
    }

    if (g_CurrentAction->materiaEffects) {
        BattleApplyMateriaEffects(g_CurrentAction->materiaEffects);
    }

    g_CurrentAction->sequenceTargetsMask = g_CurrentAction->allowedTargetsMask;
    g_CurrentAction->sequenceLength--;

    while (g_CurrentAction->sequenceLength != -1) {
        for (i = 0; i < LEN(g_CurrentAction->sequenceActions); i++) {
            s32 action = g_CurrentAction->sequenceActions[i];
            if (action == 0xFF) {
                continue;
            }

            g_CurrentAction->sequenceActions[i] = 0xFF;
            g_CurrentAction->absoluteActionIndex = action & ~SEQUENCE_ACTION_CRITICAL;
            g_CurrentAction->displayActionIndex = action & ~SEQUENCE_ACTION_CRITICAL;
            g_CurrentAction->targetFlags = 0xFF;

            BattleReloadAttackData();
            if (action & SEQUENCE_ACTION_CRITICAL) {
                g_CurrentAction->attackFlags &= ~ATTACK_NO_SURE_CRITICAL;
            }
            break;
        }

        g_BattleReflectedMask = 0;

        g_CurrentAction->allowedTargetsMask = g_CurrentAction->sequenceTargetsMask;
        g_CurrentAction->multiHitCount = g_CurrentAction->multiHitsLeft;

        BattleSelectTargets();
        BattleDropUnreachableTargets();

        if (g_CurrentAction->actionFlags & ACTION_SKIP_DEAD_TARGETS) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if (((g_CurrentAction->allowedTargetsMask >> i) & 1) &&
                    (g_BattleState.combatant[i].status & STATUS_DEATH)) {
                    g_CurrentAction->allowedTargetsMask = g_CurrentAction->allowedTargetsMask & ~(1 << i);
                }
            }
            if (!g_CurrentAction->allowedTargetsMask) {
                BattleQueueActorAnim(g_CurrentAction->animId);
                break;
            }
        } else if (!g_CurrentAction->allowedTargetsMask) {
            BattleQueueFailedAction(g_CurrentAction->failReasonTextId);
            break;
        }

        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            g_BattleNextPassTargetMasks[i] = 0;
            g_BattleReflectTargets[i] = -1;
        }

        BattleSetFormulaAndBaseDmg();

        g_BattlePassFlags |= PASS_PENDING | PASS_FIRST;
        g_BattleNextPassTargetMasks[g_CurrentAction->actorSlot] = g_CurrentAction->allowedTargetsMask;

        while (g_BattlePassFlags & PASS_PENDING) {
            if (g_BattlePassFlags & (PASS_REFLECTED | PASS_QUADRA)) {
                g_BattlePassFlags &= ~PASS_REFLECTED;

                if (g_CurrentAction->cmdIndex != CMD_SUMMON) {
                    g_CurrentAction->queueEntryType = QUEUE_ENTRY_REPEAT;
                }
            }

            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                g_BattlePassTargetMasks[i] = g_BattleNextPassTargetMasks[i];
                g_BattleNextPassTargetMasks[i] = 0;
            }

            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                s32 mask = g_BattlePassTargetMasks[i];

                if (!mask) {
                    continue;
                }

                g_CurrentAction->sourceSlot = i;
                g_CurrentAction->landedHitCount = 0;
                g_CurrentAction->multiHitsLeft = g_CurrentAction->multiHitCount;

                BattleSaveActionQueuePos();
                BattleQueueCurrentAction(mask);

                while (1) {
                    const s32 multiTargetFlags = TARGET_TOGGLE_MULTIPLE | TARGET_MULTIPLE_DEFAULT;
                    s32 pickRnd = g_CurrentAction->multiHitsLeft != 0;
                    s32 j;

                    g_CurrentAction->allowedTargetsMask = mask;
                    if (g_CurrentAction->quadraHitsLeft &&
                        (g_CurrentAction->targetFlags & multiTargetFlags) != TARGET_MULTIPLE_DEFAULT) {
                        pickRnd = 1;
                    }

                    if (g_CurrentAction->targetFlags & TARGET_RANDOM) {
                        pickRnd = 1;
                    }

                    if (g_CurrentAction->cmdIndex == CMD_SUMMON) {
                        pickRnd = 0;
                    }

                    if (pickRnd) {
                        g_CurrentAction->allowedTargetsMask = SysSelectRandomBit(g_CurrentAction->allowedTargetsMask);
                    }

                    for (j = 0; j < NUM_BATTLE_ACTOR; j++) {
                        if ((g_CurrentAction->allowedTargetsMask >> j) & 1) {
                            BattleMainDmgCalculation(i, j);
                        }
                    }

                    if (g_CurrentAction->multiHitsLeft == 0 || --g_CurrentAction->multiHitsLeft == 0) {
                        break;
                    }
                }

                BattleEndQueueTargets();
                BattleApplyActionEffect(EFFECT_PHASE_ACTION_END);
            }

            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if (g_BattleWork.turn[i].pendingHpAbsorb) {
                    BattleApplyPendingAbsorb(i, 0);
                }

                if (g_BattleWork.turn[i].pendingMpAbsorb) {
                    BattleApplyPendingAbsorb(i, 1);
                }
            }

            if (!(g_BattlePassFlags & PASS_REFLECTED)) {
                if (g_CurrentAction->quadraHitsLeft) {
                    g_CurrentAction->quadraHitsLeft--;
                }

                if (g_CurrentAction->quadraHitsLeft) {
                    s32 allowedMask = g_CurrentAction->sequenceTargetsMask;
                    if (g_CurrentAction->cmdIndex == CMD_SUMMON) {
                        allowedMask = g_BattleData.targetableMask & ENEMY_TEAM_MASK;
                    }

                    if (allowedMask) {
                        s32 k;
                        for (k = 0; k < NUM_BATTLE_ACTOR; k++) {
                            if (g_BattleState.combatant[k].status & STATUS_DEATH) {
                                allowedMask &= ~(1 << k);
                            }
                        }

                        g_BattleNextPassTargetMasks[g_CurrentAction->actorSlot] = allowedMask;
                        if (!allowedMask) {
                            g_CurrentAction->quadraHitsLeft = 0;
                        }
                    }
                }
                if (g_CurrentAction->quadraHitsLeft) {
                    g_BattlePassFlags |= PASS_QUADRA;
                } else {
                    g_BattlePassFlags &= ~PASS_PENDING;
                }
            }

            if (g_CurrentAction->actionFlags & ACTION_KEEP_CAMERA) {
                g_CurrentAction->cameraIdSingle = -4;
            } else {
                g_CurrentAction->cameraIdSingle = -1;
            }
            g_CurrentAction->cameraIdMulti = g_CurrentAction->cameraIdSingle;
        }

        if (g_CurrentAction->animId == 0x18) {
            g_CurrentAction->animId = 0x19;
        } else if (g_CurrentAction->animId == 0x19) {
            g_CurrentAction->animId = 0x1A;
        } else if (g_CurrentAction->animId == 0x1A) {
            g_CurrentAction->animId = 0x1B;
        } else if (g_CurrentAction->animId == 0x16) {
            g_CurrentAction->animId = 0x17;
            g_CurrentAction->sequenceTargetsMask = g_CurrentAction->allowedTargetsMask;
        }

        g_CurrentAction->sequenceLength--;
    }

    if (g_CurrentAction->actionFlags & ACTION_END_POSE) {
        BattleQueueActorAnim(ANIM_END_SEQUENCE);
    }

    if (g_CurrentAction->endTextId != -1) {
        BattleQueueMessage(g_CurrentAction->endTextId);
    }
}

// Does everything one hit of the current action does to a target
void BattleMainDmgCalculation(s32 sourceSlot, s32 targetSlot) {
    BattleQueueTargetEntry* target;
    s32 cap;
    s32 capMP;
    s32 oldStatus;
    s32 newStatus;
    s32 mask;
    s32 flags;
    s32 bounceTarget;
    s32 i;
    s32 j;
    s32 isReflected;
    BattleTurnWork* turnWork;

    target = BattleQueueTargetAlloc();
    target->targetSlot = targetSlot;
    target->sourceSlot = sourceSlot;
    target->flags = 0;
    g_BattleState.combatant[targetSlot].coverTargetSlot = 0xFF;
    BattleResolveCover(target);
    BattleCalcTargStats(target->targetSlot);
    if (target->targetSlot != targetSlot) {
        // someone covered the target
        BattleClearLastEntryCamera();
        g_CurrentAction->hitFlags |= ACTION_COVERED;
    }

    targetSlot = g_CurrentAction->targetSlot;
    BattleCalcAffinityFlags();
    BattleResolveAffinityPreDamage();
    if (g_CurrentAction->elements & ELEMENT_RESTORATIVE) {
        g_CurrentAction->damageFlags |= DAMAGE_HEAL;
    }
    if (!(g_CurrentAction->attackFlags & ATTACK_DAMAGES_HP)) {
        g_CurrentAction->damageFlags |= DAMAGE_MP;
    }
    if (g_BattleState.combatant[targetSlot].stateFlags & UNIT_AUTO_EVADE) {
        g_CurrentAction->hitFlags |= ACTION_MISS;
    }
    if (!(g_CurrentAction->hitFlags & ACTION_MISS)) {
        BattleDmgFormulaRun();
    }
    BattleApplyActionEffect(EFFECT_PHASE_AFTER_DAMAGE);
    if (g_CurrentAction->power == 0) {
        g_CurrentAction->hitFlags |= ACTION_NO_DAMAGE;
    }
    if (BattleUnitIsImmuneToAttack(targetSlot) != 0) {
        g_CurrentAction->affinityFlags = AFFINITY_NULLIFY;
    }

    isReflected = 0;
    BattleResolveAffinityPostDamage();
    if (!(g_CurrentAction->attackFlags & ATTACK_NO_REFLECT) && !((g_BattleReflectedMask >> targetSlot) & 1)) {
        isReflected = (g_CurrentAction->targetStatus >> 18) & 1; // STATUS_REFLECT
    }
    if (!(g_CurrentAction->attackFlags & ATTACK_HITS_LIVING) && !isReflected &&
        !(g_CurrentAction->targetStatus & STATUS_DEATH) &&
        !(g_CurrentAction->affinityFlags & (AFFINITY_DEATH | AFFINITY_ABSORB | AFFINITY_FULL_CURE))) {
        g_CurrentAction->hitFlags |= ACTION_MISS;
    }

    if (!(g_CurrentAction->hitFlags & ACTION_MISS)) {
        g_CurrentAction->landedHitCount++;
        target->flags |= TARGET_ENTRY_HIT;
        BattleApplyActionEffect(EFFECT_PHASE_LANDED_HIT);
        if (g_CurrentAction->actorSlot != targetSlot) {
            g_CurrentAction->hitMask |= 1 << targetSlot;
        }
        if (g_CurrentAction->hitFlags & ACTION_STEAL) {
            BattleAttemptStealFromEnemy();
        }
        if (isReflected) {
            // An opponent gets the action back; one of the same side sends it to a random opponent
            if (BattleIsOpposingTeams(sourceSlot, targetSlot) != 0) {
                bounceTarget = sourceSlot;
            } else {
                if (g_BattleReflectTargets[targetSlot] == -1) {
                    g_BattleReflectTargets[targetSlot] = SysGetLsbNumber(BattleGetRndOpponentBit(targetSlot));
                }
                bounceTarget = g_BattleReflectTargets[targetSlot];
            }
            g_BattlePassFlags |= PASS_REFLECTED;
            g_BattleNextPassTargetMasks[targetSlot] |= 1 << bounceTarget;
            BattleClearHitResult();
            turnWork = g_CurrentAction->turnWork;
            if (turnWork->statusProtectionMask & STATUS_REFLECT) {
                g_BattleReflectedMask |= 1 << targetSlot;
            } else if (turnWork->reflectsLeft != 0) {
                turnWork->reflectsLeft--;
            } else {
                g_CurrentAction->targetStatusChanges[1] |= STATUS_REFLECT;
            }
            g_CurrentAction->hitFlags |= ACTION_NO_DAMAGE;
            target->flags |= TARGET_ENTRY_REFLECT;
            if (targetSlot < NUM_PARTY) {
                g_CurrentAction->hurtAnimScript = ANIM_REFLECT;
            }
        }
        if (g_CurrentAction->hitFlags & ACTION_BARRIER) {
            target->flags |= TARGET_ENTRY_BARRIER;
        }
        if (g_CurrentAction->hitFlags & ACTION_M_BARRIER) {
            target->flags |= TARGET_ENTRY_M_BARRIER;
        }
    } else {
        BattleClearHitResult();
    }

    if (targetSlot < NUM_PARTY) {
        cap = g_BattleWork.party[targetSlot].capHP;
        capMP = g_BattleWork.party[targetSlot].capMP;
    } else {
        cap = 9999;
        capMP = 999;
    }
    if (g_CurrentAction->damageFlags & DAMAGE_MP) {
        cap = capMP;
    }
    if (cap < g_CurrentAction->tmpDamage) {
        g_CurrentAction->tmpDamage = cap;
    }
    if (BattleIsDamageNullified(targetSlot) != 0) {
        g_CurrentAction->tmpDamage = 0;
    }
    if (g_CurrentAction->tmpDamage != 0) {
        // All Lucky 7s hits for 7777
        cap = g_BattleWork.turn[g_CurrentAction->actorSlot].prevHP;
        if (cap == LUCKY_7777) {
            g_CurrentAction->tmpDamage = cap;
        }
    }

    // What to show for this hit
    flags = g_CurrentAction->hitFlags;
    if (!(flags & 3)) {
        if (!(g_CurrentAction->damageFlags & DAMAGE_HEAL) && (g_CurrentAction->actorSlot != targetSlot)) {
            g_CurrentAction->provokedMask |= 1 << targetSlot;
        }
        if (g_CurrentAction->displayDamage == DAMAGE_TEXT_NONE) {
            g_CurrentAction->displayDamage = g_CurrentAction->tmpDamage;
        }
        g_CurrentAction->targetImpactEffectId = g_CurrentAction->impactEffectId;
        if (g_CurrentAction->damageFlags & DAMAGE_CRITICAL) {
            g_CurrentAction->targetImpactSfxId = g_CurrentAction->impactSfxIds[1];
        } else {
            g_CurrentAction->targetImpactSfxId = g_CurrentAction->impactSfxIds[0];
        }
        if ((g_CurrentAction->damageFlags & DAMAGE_HEAL) || (g_CurrentAction->displayDamage == 0)) {
            g_CurrentAction->hurtAnimScript = ANIM_NO_REACTION;
        } else {
            BattleSelectHurtAnim(0);
        }
    } else if (flags & 1) {
        g_CurrentAction->targetImpactSfxId = g_CurrentAction->impactSfxIds[2];
    } else {
        g_CurrentAction->targetImpactSfxId = g_CurrentAction->impactSfxIds[0];
        if (g_CurrentAction->affinityFlags & AFFINITY_DEATH) {
            BattleSelectHurtAnim(0);
        }
    }

    if (!(g_CurrentAction->hitFlags & ACTION_MISS)) {
        // Change the statuses that the target isn't protected against. Slow and Haste replace each
        // other, Sadness and Fury cancel each other
        mask = ~g_CurrentAction->targetProtectionStatus;
        oldStatus = g_CurrentAction->targetStatus;
        newStatus = oldStatus;
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 2; j++) {
                if (g_CurrentAction->targetStatusChanges[0] & g_BattleOpposedStatuses[i][j]) {
                    if ((i == 1) && (newStatus & g_BattleOpposedStatuses[1][j ^ 1])) {
                        g_CurrentAction->targetStatusChanges[0] &= ~g_BattleOpposedStatuses[1][j];
                    }
                    g_CurrentAction->targetStatusChanges[1] |= g_BattleOpposedStatuses[i][j ^ 1];
                }
            }
        }
        if (g_CurrentAction->displayDamage == DAMAGE_TEXT_DEATH) {
            mask |= STATUS_DEATH;
        }
        newStatus |= g_CurrentAction->targetStatusChanges[0] & mask;
        newStatus &= ~(g_CurrentAction->targetStatusChanges[1] & mask);
        newStatus ^= g_CurrentAction->targetStatusChanges[2] & mask;
        g_CurrentAction->targetStatus = newStatus;
        g_BattleState.combatant[targetSlot].status = newStatus;
        if (oldStatus != newStatus) {
            if (newStatus & g_CurrentAction->targetStatusChangeMask) {
                if (g_CurrentAction->actorSlot != targetSlot) {
                    g_CurrentAction->provokedMask |= 1 << targetSlot;
                }
            }
            if ((oldStatus ^ newStatus) & STATUS_DEATH) {
                BattleSelectHurtAnim(oldStatus & STATUS_DEATH);
            } else {
                target->flags |= TARGET_ENTRY_STATUS;
            }
        } else {
            g_CurrentAction->hitFlags |= ACTION_STATUS_UNCHANGED;
        }
    } else {
        g_CurrentAction->hitFlags |= ACTION_STATUS_UNCHANGED;
    }

    BattleApplyDamageAndChargeLimitGauge();
    if ((g_CurrentAction->hitFlags & (ACTION_MISS | ACTION_SHOW_MISS)) == (ACTION_MISS | ACTION_SHOW_MISS)) {
        g_CurrentAction->hitFlags &= ~ACTION_NO_DAMAGE;
    }
    if (!(g_CurrentAction->hitFlags & ACTION_NO_DAMAGE)) {
        BattleCreateImpactData(target, g_CurrentAction->displayDamage, g_CurrentAction->damageFlags,
                               g_CurrentAction->targetImpactSfxId, g_CurrentAction->targetImpactEffectId);
    } else if (g_CurrentAction->hitFlags & ACTION_STATUS_UNCHANGED) {
        BattleQueueUnassignedResultDisplay(target);
    }
    if (!(g_CurrentAction->attackFlags & ATTACK_NO_DRAIN)) {
        BattleApplyDefaultAbsorbEffect();
    }
    if (g_CurrentAction->actionFlags & ACTION_MP_ABSORB) {
        BattleAddPendingAbsorb(g_CurrentAction->sourceSlot, g_CurrentAction->targetSlot,
                               g_CurrentAction->tmpDamage / 100, ABSORB_MP);
    }
    if (g_CurrentAction->actionFlags & ACTION_HP_ABSORB) {
        BattleAddPendingAbsorb(g_CurrentAction->sourceSlot, g_CurrentAction->targetSlot,
                               g_CurrentAction->tmpDamage / 10, ABSORB_HP);
    }
    if (targetSlot < NUM_PARTY && g_CurrentAction->actorSlot >= START_ENEMY) {
        if (g_CurrentAction->partyWork->enemySkillMateriaData && (g_CurrentAction->cmdIndex == CMD_ENEMY_SKILL)) {
            BattleLearnEnemySkill();
        }
    }

    target->targetStatus = g_BattleState.combatant[targetSlot].status;
    target->hurtAnimScript = g_CurrentAction->hurtAnimScript;
    if (g_CurrentAction->hitFlags & ACTION_COVERED) {
        target->hurtAnimScript = ANIM_COVER;
    }
    if (g_BattleState.combatant[targetSlot].status & STATUS_DEATH) {
        target->flags = (target->flags | TARGET_ENTRY_KILL) & ~TARGET_ENTRY_STATUS;
        g_CurrentAction->killedMask |= 1 << targetSlot;
        if (g_CurrentAction->cmdIndex == CMD_FLASH) {
            if (g_BattleData.actors[targetSlot].deathType < 17) {
                g_BattleData.actors[targetSlot].deathType = 8;
            }
            BattleCreateImpactData(target, DAMAGE_TEXT_DEATH, 0, g_CurrentAction->targetImpactSfxId,
                                   g_CurrentAction->impactEffectId);
        }
    }
}
