//! PSYQ=3.3
#include "combat.h"

static inline void CondorAddPopup(CondorUnit* unit, u8 value) {
    s16 slot;

    slot = CondorFreePopup();
    if (slot != 0xFF) {
        g_CondorPopups[slot].timer = 1;
        g_CondorPopups[slot].value = value;
        g_CondorPopups[slot].x = unit->pos.vx;
        g_CondorPopups[slot].y = unit->pos.vy;
        CondorInitPopupDigits(slot, value);
    }
}

// Takes the damage from the points of a unit and lets it fall when none are left.
void CondorApplyDamage(CondorUnit* target) {
    u8 damage;
    s16 hp;

    damage = target->damage;
    target->anim = CONDOR_ANIM_HURT;
    CondorResetUnitAnim(target);
    CondorAddPopup(target, damage);
    hp = target->hp;
    hp -= damage;
    if (hp < 0) {
        hp = 0;
    }
    target->hp = hp;
    if (g_CondorCurUnit != -1) {
        CondorDrawUnitHpText();
    }
    if (hp == 0) {
        CondorKillUnit(target);
    } else {
        CondorPlayUnitSound(0xE1, target->pos.vx);
    }
}

// The timers start again even for a unit that is still hurt from the last time.
static inline void CondorHurt(CondorUnit* weapon, CondorUnit* target) {
    target->flags |= CONDOR_UNIT_HURT;
    if (target->hitTimer == 0) {
        target->hitTimer = 40;
    }
    target->stepTimer = 0;
    target->damage = CondorCalcDamage(weapon, target);
    CondorApplyDamage(target);
}

// Stones that roll hurt all the time, everything else only once in a while.
s16 CondorHitEnemies(CondorUnit* weapon) {
    CondorUnit* target;
    s16 i;

    CondorFindOverlaps(weapon, 20, 40);
    if (g_CondorHitCount == 0) {
        return 0;
    }
    for (i = 0; i < g_CondorHitCount; i++) {
        target = g_CondorHits[i].unit;
        switch (weapon->frame) {
        case 4:
        case 5:
            CondorHurt(weapon, target);
            return 1;
        default:
            if (!(target->flags & CONDOR_UNIT_HURT) && target->hitTimer == 0) {
                target->flags |= CONDOR_UNIT_HURT;
                target->hitTimer = 40;
                target->stepTimer = 0;
                target->damage = CondorCalcDamage(weapon, target);
                CondorApplyDamage(target);
            }
            break;
        }
    }
    return 0;
}

// Hurts the first one that it finds. The result is 1 if there was one.
s16 CondorHitAllies(CondorUnit* weapon) {
    s16 i;
    CondorUnit* target;

    CondorFindOverlaps(weapon, 0, CONDOR_ALLIES);
    if (g_CondorHitCount == 0) {
        return 0;
    }
    for (i = 0; i < g_CondorHitCount; i++) {
        target = g_CondorHits[i].unit;
        if (!(target->flags & CONDOR_UNIT_HURT)) {
            CondorHurt(weapon, target);
            return 1;
        }
    }
    return 0;
}
