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

// Left: the order of the constants of the sound, and with it s1 and s2 for the unit and the damage.
// Takes the damage from the points of a unit and lets it fall when none are left.
void CondorApplyDamage(CondorUnit* target) {
    u8 damage;
    s16 hp;

    damage = target->damage;
    target->anim = 3;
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
