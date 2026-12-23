//! PSYQ=3.3 CC1=2.6.3
#include "weapon_throw.h"

// Sticks in the target and fades.
void MagicDrawStab(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX facing;
    VECTOR offset;
    VECTOR axis;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicForward, &g_MagicThrowDirection, &axis), &facing, &axis);
    MulMatrix2(&facing, &matrix);
    SET_THROW_MODEL(matrix, offset, 380);
    DRAW_THROW_MODEL(effect, 22, 512);
    if (!g_BattlePaused) {
        if (effect->frame < 6) {
            MOVE_THROW(effect);
        }
        effect->frame++;
    }
}

// The same, but it turns over and over and bounces off.
void MagicDrawSpinningThrow(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX facing;
    VECTOR offset;
    VECTOR axis;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicForward, &g_MagicThrowDirection, &axis), &facing, &axis);
    MulMatrix2(&facing, &matrix);
    SET_THROW_MODEL(matrix, offset, 0);
    DRAW_THROW_MODEL(effect, 6, 170);
    if (!g_BattlePaused) {
        MOVE_THROW(effect);
        if (effect->frame >= 5) {
            effect->pos.vy += effect->pos.pad;
            effect->pos.pad += effect->pos.pad >> 1;
        }
        effect->angle += effect->spin;
        effect->frame++;
    }
}

void MagicUpdateStab(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    MagicThrowEffect* weapon;
    VECTOR unused; // the original reserves this space
    s32 speed;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        LAUNCH_THROW(weapon, speed, MagicDrawStab, 6);
        SET_THROW_VELOCITY(weapon, speed);
    }
    UPDATE_THROW_HIT(effect, 6, 0x32);
}

void MagicUpdateSpinningThrow(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    MagicThrowEffect* weapon;
    VECTOR unused; // the original reserves this space
    s32 speed;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        LAUNCH_THROW(weapon, speed, MagicDrawSpinningThrow, 5);
        weapon->pos.pad = -12;
        SET_THROW_VELOCITY(weapon, speed);
        weapon->angle = 0;
        weapon->spin = 800;
    }
    UPDATE_THROW_HIT(effect, 5, 0x32);
}

void MagicBeginAnimation(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;

    effect->startFrame = EFFECT_DONE;
    AIM_THROW(rotation, matrix);
    switch (g_MagicWeaponVariant) {
    case 0:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateStab)];
        break;
    case 1:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSpinningThrow)];
        break;
    }
    effect->trail = 0;
}
