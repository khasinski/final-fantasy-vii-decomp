//! PSYQ=3.3 CC1=2.6.3
#include "wpsi.h"

// Thrown in an arc.
void MagicDrawArcThrow(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX facing;
    VECTOR direction;
    VECTOR axis;
    s32 scale;
    s32 height;

    scale = MagicGetRotationAxis(&g_MagicCasterFront, &g_MagicThrowDirection, &axis) / 190 + 1;
    height = (-(rsin(effect->pos.pad) * 300) >> 12) * scale;
    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy + height;
    matrix.t[2] = effect->pos.vz;
    direction.vx = matrix.t[0] - g_MagicThrowLastPos.vx;
    direction.vy = matrix.t[1] - g_MagicThrowLastPos.vy;
    direction.vz = matrix.t[2] - g_MagicThrowLastPos.vz;
    VectorNormal(&direction, &direction);
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicForward, &direction, &axis), &facing, &axis);
    MulMatrix2(&facing, &matrix);
    if (!g_BattlePaused && effect->frame < 10) {
        g_MagicThrowLastPos.vx = matrix.t[0];
        g_MagicThrowLastPos.vy = matrix.t[1];
        g_MagicThrowLastPos.vz = matrix.t[2];
    }
    SET_THROW_MODEL(matrix, direction, 420);
    DRAW_THROW_MODEL(effect, 22, 512);
    if (!g_BattlePaused) {
        if (effect->frame < 10) {
            MOVE_THROW(effect);
            effect->pos.pad += effect->velocity.pad;
        }
        effect->frame++;
    }
}

// Thrown straight at the target, where it stays.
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
    SET_THROW_MODEL(matrix, direction, 420);
    DRAW_THROW_MODEL(effect, 22, 512);
    if (!g_BattlePaused) {
        if (effect->frame < 5) {
            MOVE_THROW(effect);
        }
        effect->frame++;
    }
}

// Thrown through the target, with the trails behind it.
void MagicDrawPiercingThrow(void) {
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
    SET_THROW_MODEL(matrix, direction, 420);
    DRAW_THROW_MODEL(effect, 12, 227);
    if (!g_BattlePaused) {
        MOVE_THROW(effect);
        g_MagicThrowLastPos = g_MagicThrowPos;
        g_MagicThrowPos = effect->pos;
        effect->frame++;
    }
}

void MagicUpdateArcThrow(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    MagicThrowEffect* weapon;
    s32 speed;
    VECTOR unused; // the original reserves this space

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        LAUNCH_THROW(weapon, speed, MagicDrawArcThrow, 10);
        SET_THROW_VELOCITY(weapon, speed);
        weapon->pos.pad = weapon->velocity.pad = 0xCC;
        g_MagicThrowLastPos.vx = weapon->pos.vx - weapon->velocity.vx;
        g_MagicThrowLastPos.vy = weapon->pos.vy - weapon->velocity.vy;
        g_MagicThrowLastPos.vz = weapon->pos.vz - weapon->velocity.vz;
    }
    UPDATE_THROW_HIT(effect, 11, 0x156);
}

void MagicUpdateThrow(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    MagicThrowEffect* weapon;
    s32 speed;
    VECTOR unused; // the original reserves this space

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        LAUNCH_THROW(weapon, speed, MagicDrawThrow, 5);
        SET_THROW_VELOCITY(weapon, speed);
    }
    UPDATE_THROW_HIT(effect, 5, 0x156);
}

#define SET_TRAIL_STYLE(n, start)                                                                                      \
    g_MagicTrailStyles[n].farColor.r = 0x80;                                                                           \
    g_MagicTrailStyles[n].farColor.g = 0x80;                                                                           \
    g_MagicTrailStyles[n].farColor.b = 0x80;                                                                           \
    g_MagicTrailStyles[n].color.r = 4;                                                                                 \
    g_MagicTrailStyles[n].color.g = 4;                                                                                 \
    g_MagicTrailStyles[n].color.b = 4;                                                                                 \
    g_MagicTrailStyles[n].angle = start;                                                                               \
    g_MagicTrailStyles[n].spin = -300;                                                                                 \
    g_MagicTrailStyles[n].twist = 0x60;                                                                                \
    g_MagicTrailStyles[n].height = 0;                                                                                  \
    g_MagicTrailStyles[n].heightStep = -0x20;                                                                          \
    g_MagicTrailStyles[n].width = 8;                                                                                   \
    g_MagicTrailStyles[n].widthStep = 8;                                                                               \
    g_MagicTrailStyles[n].length = -400

void MagicUpdatePiercingThrow(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    MagicThrowEffect* child;
    s32 value;
    VECTOR unused; // the original reserves this space

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        g_MagicThrowDirection.vx = g_MagicTargetPos.vx - g_MagicCasterPos.vx;
        g_MagicThrowDirection.vy = g_MagicTargetPos.vy - g_MagicCasterPos.vy;
        g_MagicThrowDirection.vz = g_MagicTargetPos.vz - g_MagicCasterPos.vz;
        value = SquareRoot0(VectorNormal(&g_MagicThrowDirection, &g_MagicThrowDirection)) * 3 / 7;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPiercingThrow)];
        child->pos = g_MagicCasterPos;
        SET_THROW_VELOCITY(child, value);
        g_MagicThrowPos = child->pos;
        g_MagicThrowLastPos.vx = child->pos.vx - child->velocity.vx;
        g_MagicThrowLastPos.vy = child->pos.vy - child->velocity.vy;
        g_MagicThrowLastPos.vz = child->pos.vz - child->velocity.vz;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawTrail)];
        value = 0;
        child->trail = value;
        SET_TRAIL_STYLE(0, 0);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawTrail)];
        value = 1;
        child->trail = value;
        SET_TRAIL_STYLE(1, 0x800);
    }
    UPDATE_THROW_HIT(effect, 6, 0x156);
}

void MagicBeginAnimation(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;

    effect->startFrame = EFFECT_DONE;
    AIM_THROW(rotation, matrix);
    switch (g_MagicWeaponVariant) {
    case 0:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateArcThrow)];
        break;
    case 1:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateThrow)];
        break;
    case 2:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePiercingThrow)];
        break;
    }
    effect->trail = 0;
    MagicClearTrails();
}
