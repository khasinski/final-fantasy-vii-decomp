//! PSYQ=3.3
#include "combat.h"
#include "open_menu.h"

void CondorPlayAttackSound(CondorUnit* unit) {
    switch (unit->type) {
    case 19:
        CondorPlayUnitSound(0xE3, unit->pos.vx);
        break;
    case 4:
        CondorPlayUnitSound(0xE4, unit->pos.vx);
        break;
    case 12:
    case 13:
    case 18:
        CondorPlayUnitSound(0xE1, unit->pos.vx);
        break;
    case 17:
        CondorPlayUnitSound(0xE8, unit->pos.vx);
        break;
    default:
        CondorPlayUnitSound(0xE2, unit->pos.vx);
        break;
    }
}

// The first version does not notice when the other one has died in the meantime.
#ifdef RETAIL_JP
#define CONDOR_IS_GONE(unit) 0
#else
#define CONDOR_IS_GONE(unit) ((unit)->flags == 0 || (unit)->deadTimer != 0)
#endif

static inline void CondorShowDuelDamage(CondorUnit* unit, CondorUnit* target) {
    s16 slot;
    s32 damage;

    slot = CondorFreePopup();
    if (slot != 0xFF) {
        g_CondorPopups[slot].timer = 1;
        damage = CondorCalcDamage(unit, target);
        g_CondorPopups[slot].value = damage;
        g_CondorPopups[slot].x = target->pos.vx;
        g_CondorPopups[slot].y = target->pos.vy;
        CondorInitPopupDigits(slot, g_CondorPopups[slot].value);
    }
}

// One step of the blow that a unit gives another. The result is 0 while it goes on,
// 1 when the other one still stands and 2 when it does not.
s16 CondorDuel(s32 index, s32 other) {
    CondorUnit* unit;
    CondorUnit* target;
    CondorUnit* weapon;
    s16 slot;
    s16 value; // first the step and then what is left of the points

    unit = &g_CondorUnits[index];
    target = &g_CondorUnits[other];
    value = unit->duelStep;
    switch (value) {
    case 1:
        unit->anim = 2;
        unit->animFlags |= 2;
        CondorResetUnitAnim(unit);
        unit->duelStep = 2;
        CondorPlayAttackSound(unit);
        unit->weapon = 0xFF;
        slot = CondorSpawnProjectile(unit, unit->type);
        if (slot != -1) {
            unit->weapon = slot;
            weapon = &g_CondorUnits[slot];
            weapon->anim = 7;
            weapon->stepReload = 1;
            weapon->stepTimer = 1;
            weapon->unitClass = index;
            if ((s16)CondorResetUnitAnim(weapon) == 0) {
                weapon->flags = 0;
            }
        }
        break;
    case 2:
        if (unit->frameTimer == 0xFF) {
            unit->anim = 0;
            CondorResetUnitAnim(unit);
            unit->duelStep = 3;
            if (CONDOR_IS_GONE(target)) {
                unit->duelStep = 5;
            }
            if (g_CondorSubMode == 5 && unit->weapon != 0xFF) {
                g_CondorUnits[unit->weapon].flags = 0;
            }
        } else if (g_CondorSubMode == 5 && unit->weapon != 0xFF) {
            CondorUnit* thrown = &g_CondorUnits[unit->weapon];
            if (thrown->flags != 0) {
                CondorStepEffectAnim(thrown);
            }
        }
        break;
    case 3:
        CondorShowDuelDamage(unit, target);
        target->animFlags |= 2;
        if (target->anim != 2 && target->anim != 3) {
            target->anim = 3;
            CondorResetUnitAnim(target);
            unit->duelStep = 4;
        } else {
            unit->duelStep = 5;
        }
        break;
    case 4:
        if (target->frameTimer == 0xFF || target->anim != 3) {
            if (target->anim != 2 && target->anim != 3) {
                target->anim = 0;
                CondorResetUnitAnim(target);
            }
            unit->duelStep = 5;
        }
        break;
    case 5:
        unit->duelStep = 0;
        unit->damage = 120;
        unit->anim = 0;
        CondorResetUnitAnim(unit);
        value = target->hp;
        value -= CondorCalcDamage(unit, target);
        if (value < 0) {
            value = 0;
        }
        target->hp = value;
        if (g_CondorCurUnit != -1) {
            CondorDrawUnitHpText();
        }
        if (!CONDOR_IS_GONE(target)) {
            if (value == 0) {
                if (target->type >= 16) {
                    if (g_CondorCurUnit == -1) {
                        g_CondorCurUnit = unit - g_CondorUnits;
                        CondorDrawUnitHpText();
                        g_CondorCurUnit = -1;
                    }
                    CondorOpenUnitMenu(11, 10, unit - g_CondorUnits);
                }
                if (target == &g_CondorUnits[unit->owner]) {
                    unit->owner = 0xFF;
                    unit->targetY = 0;
                    unit->targetX = 0;
                    unit->vel.vy = 0;
                    unit->vel.vx = 0;
                    unit->animFlags &= 0xFC;
                }
                CondorKillUnit(target);
                return 2;
            }
            if (target->anim != 2 && target->anim != 3) {
                target->anim = 0;
#ifdef RETAIL_JP
                CondorResetUnitAnim(unit); // the wrong one
#else
                CondorResetUnitAnim(target);
#endif
            }
            return 1;
        }
        return 2;
    }
    return 0;
}

// Goes on with the battle, and with the menu of the unit that had one.
void CondorEndMeleeDuel(s32 index, s32 other) {
    g_CondorSubMode = 0;
    g_CondorPauseFlag = 0;
    g_CondorUnits[index].duelStep = 0;
    g_CondorUnits[other].duelStep = 0;

    if (g_CondorDuelAbort == 0) {
        g_CondorCurUnit = g_CondorFocusUnit;
        if (g_CondorUnits[g_CondorFocusUnit].flags != 0 &&
            g_CondorUnits[g_CondorFocusUnit].deadTimer == 0) {
            g_CondorFlagC = 0;
            if (CondorCanFight(&g_CondorUnits[g_CondorFocusUnit]) != 0) {
                CondorRefreshUnitUi();
            } else {
                CondorStartPhase(1);
            }
        } else {
            CondorStartPhase(1);
        }
    } else {
        g_CondorUiState = 1;
        g_CondorCurUnit = -1;
        CondorStartPhase(1);
    }

    g_CondorDuelAbort = 0;
}
