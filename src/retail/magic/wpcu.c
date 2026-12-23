//! PSYQ=3.3 CC1=2.6.3
#include "weapon_throw.h"

// Straight at the target, where it sticks and fades.
void MagicDrawThrow(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX facing;
    VECTOR direction;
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
    SET_THROW_MODEL(matrix, direction, 380);
    DRAW_THROW_MODEL(effect, 22, 512);
    if (!g_BattlePaused) {
        if (effect->frame < 4) {
            MOVE_THROW(effect);
        }
        effect->frame++;
    }
}

void MagicUpdateThrow(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    MagicThrowEffect* weapon;
    VECTOR unused; // the original reserves this space
    s32 speed;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        LAUNCH_THROW(weapon, speed, MagicDrawThrow, 4);
        SET_THROW_VELOCITY(weapon, speed);
    }
    UPDATE_THROW_HIT(effect, 4, 0x12);
}

void MagicBeginAnimation(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;

    effect->startFrame = EFFECT_DONE;
    AIM_THROW(rotation, matrix);
    switch (g_MagicWeaponVariant) {
    case 0:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateThrow)];
        break;
    }
    effect->trail = 0;
}
