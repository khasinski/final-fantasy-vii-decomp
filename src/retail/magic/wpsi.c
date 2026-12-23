//! PSYQ=3.3 CC1=2.6.3
#include "wpsi.h"

extern s32 g_MagicFirstTarget;
extern s32 g_MagicCaster;
extern s32* g_MagicWeaponResource;
extern s32 g_MagicWeaponVariant;
extern SVECTOR g_MagicTargetPos;
extern SVECTOR g_MagicCasterPos; // pad: the caster's yaw
extern VECTOR g_MagicCasterFront;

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
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    direction.vx = 0;
    direction.vy = 0;
    direction.vz = 420;
    ApplyMatrixLV(&matrix, &direction, &direction);
    matrix.t[0] += direction.vx;
    matrix.t[1] += direction.vy;
    matrix.t[2] += direction.vz;
    SetTransMatrix(&matrix);
    THROW_MODEL->model = g_MagicWeaponResource;
    THROW_MODEL->flags = MODEL_DEPTH_CUE;
    THROW_MODEL->uvOffset = 0;
    THROW_MODEL->color = 0;
    THROW_MODEL->tpage = 0;
    THROW_MODEL->clut = 0;
    if (effect->frame >= 22) {
        THROW_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        THROW_MODEL->color = (effect->frame - 22) * 0x200;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(THROW_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 10) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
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
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    direction.vx = 0;
    direction.vy = 0;
    direction.vz = 420;
    ApplyMatrixLV(&matrix, &direction, &direction);
    matrix.t[0] += direction.vx;
    matrix.t[1] += direction.vy;
    matrix.t[2] += direction.vz;
    SetTransMatrix(&matrix);
    THROW_MODEL->model = g_MagicWeaponResource;
    THROW_MODEL->flags = MODEL_DEPTH_CUE;
    THROW_MODEL->uvOffset = 0;
    THROW_MODEL->color = 0;
    THROW_MODEL->tpage = 0;
    THROW_MODEL->clut = 0;
    if (effect->frame >= 22) {
        THROW_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        THROW_MODEL->color = (effect->frame - 22) * 0x200;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(THROW_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 5) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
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
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    direction.vx = 0;
    direction.vy = 0;
    direction.vz = 420;
    ApplyMatrixLV(&matrix, &direction, &direction);
    matrix.t[0] += direction.vx;
    matrix.t[1] += direction.vy;
    matrix.t[2] += direction.vz;
    SetTransMatrix(&matrix);
    THROW_MODEL->model = g_MagicWeaponResource;
    THROW_MODEL->flags = MODEL_DEPTH_CUE;
    THROW_MODEL->uvOffset = 0;
    THROW_MODEL->color = 0;
    THROW_MODEL->tpage = 0;
    THROW_MODEL->clut = 0;
    if (effect->frame >= 12) {
        THROW_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        THROW_MODEL->color = (effect->frame - 12) * 227;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(THROW_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        g_MagicThrowLastPos = g_MagicThrowPos;
        g_MagicThrowPos = effect->pos;
        effect->frame++;
    }
}

void MagicUpdateArcThrow(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    MagicThrowEffect* weapon;
    s32 speed;
    VECTOR unused;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        g_MagicThrowDirection.vx = g_MagicTargetPos.vx - g_MagicCasterPos.vx;
        g_MagicThrowDirection.vy = g_MagicTargetPos.vy - g_MagicCasterPos.vy;
        g_MagicThrowDirection.vz = g_MagicTargetPos.vz - g_MagicCasterPos.vz;
        speed = SquareRoot0(VectorNormal(&g_MagicThrowDirection, &g_MagicThrowDirection)) / 10;
        weapon = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawArcThrow)];
        weapon->pos = g_MagicCasterPos;
        weapon->velocity.vx = (speed * g_MagicThrowDirection.vx) >> 12;
        weapon->velocity.vy = (speed * g_MagicThrowDirection.vy) >> 12;
        weapon->velocity.vz = (speed * g_MagicThrowDirection.vz) >> 12;
        weapon->pos.pad = weapon->velocity.pad = 0xCC;
        g_MagicThrowLastPos.vx = weapon->pos.vx - weapon->velocity.vx;
        g_MagicThrowLastPos.vy = weapon->pos.vy - weapon->velocity.vy;
        g_MagicThrowLastPos.vz = weapon->pos.vz - weapon->velocity.vz;
    }
    if (effect->frame == 11) {
        BattleQueueTargetImpact(g_MagicFirstTarget);
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTargetPos), 0x156);
    }
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicUpdateThrow(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    MagicThrowEffect* weapon;
    s32 speed;
    VECTOR unused;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        g_MagicThrowDirection.vx = g_MagicTargetPos.vx - g_MagicCasterPos.vx;
        g_MagicThrowDirection.vy = g_MagicTargetPos.vy - g_MagicCasterPos.vy;
        g_MagicThrowDirection.vz = g_MagicTargetPos.vz - g_MagicCasterPos.vz;
        speed = SquareRoot0(VectorNormal(&g_MagicThrowDirection, &g_MagicThrowDirection)) / 5;
        weapon = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawThrow)];
        weapon->pos = g_MagicCasterPos;
        weapon->velocity.vx = (speed * g_MagicThrowDirection.vx) >> 12;
        weapon->velocity.vy = (speed * g_MagicThrowDirection.vy) >> 12;
        weapon->velocity.vz = (speed * g_MagicThrowDirection.vz) >> 12;
    }
    if (effect->frame == 5) {
        BattleQueueTargetImpact(g_MagicFirstTarget);
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTargetPos), 0x156);
    }
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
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
    VECTOR unused;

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
        child->velocity.vx = (value * g_MagicThrowDirection.vx) >> 12;
        child->velocity.vy = (value * g_MagicThrowDirection.vy) >> 12;
        child->velocity.vz = (value * g_MagicThrowDirection.vz) >> 12;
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
    if (effect->frame == 6) {
        BattleQueueTargetImpact(g_MagicFirstTarget);
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTargetPos), 0x156);
    }
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicStartWeapon(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;

    effect->startFrame = EFFECT_DONE;
    BattleGetPartPosition(g_MagicFirstTarget, g_BattleModels[g_MagicFirstTarget].boneIndices[0], &g_MagicTargetPos);
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &g_MagicCasterPos);
    g_MagicCasterPos.pad = g_BattleModels[g_MagicCaster].rootRot.vy;
    rotation.vx = 0;
    rotation.vy = g_MagicCasterPos.pad;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    ApplyMatrixLV(&matrix, &g_MagicForward, &g_MagicCasterFront);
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
