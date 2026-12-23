//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;      // pad: how far along the arc
    SVECTOR velocity; // pad: the same for one frame
    s16 angleX;
    s16 spinX;
    s16 angleZ;
    s16 spinZ;
    s16 pad1C;
    s16 pad1E;
} MagicThrowEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define THROW_MODEL ((ModelRenderDesc*)0x1F800000)
#define THROW_FRAMES 30

extern MagicThrowEffect g_BattleEffectSlots[];
extern VECTOR g_MagicForward;
extern s32 g_MagicFirstTarget;
extern s32 g_MagicCaster;
extern s32* g_MagicWeaponResource;
extern s32 g_MagicWeaponVariant;
extern SVECTOR g_MagicTargetPos;
extern SVECTOR g_MagicCasterPos; // pad: the caster's yaw
extern VECTOR g_MagicCasterFront;
extern VECTOR g_MagicThrowDirection;
extern SVECTOR g_MagicThrowLastPos;

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);

// Thrown point first in an arc; it bounces up from the target.
void MagicDrawThrow(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX facing;
    VECTOR direction;
    VECTOR axis;
    s32 scale;
    s32 height;

    if (effect->frame < 12) {
        scale = MagicGetRotationAxis(&g_MagicCasterFront, &g_MagicThrowDirection, &axis) / 190 + 1;
        height = (-(rsin(effect->pos.pad) * 400) >> 12) * scale;
    } else {
        height = effect->pos.pad;
    }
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
    if (!g_BattlePaused) {
        g_MagicThrowLastPos.vx = matrix.t[0];
        g_MagicThrowLastPos.vy = matrix.t[1];
        g_MagicThrowLastPos.vz = matrix.t[2];
    }
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    direction.vx = 0;
    direction.vy = 0;
    direction.vz = 80;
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
    if (effect->frame >= 24) {
        THROW_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        THROW_MODEL->color = (effect->frame - 24) * 682;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(THROW_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= THROW_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->pos.pad += effect->velocity.pad;
        if (effect->frame == 12) {
            effect->pos.pad = 0;
            effect->velocity.pad = -(rand() % 30 + 60);
        }
        effect->frame++;
    }
}

// The same, but it turns over and over.
void MagicDrawSpinningThrow(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX unused;
    VECTOR direction;
    VECTOR axis;
    s32 scale;
    s32 height;

    scale = MagicGetRotationAxis(&g_MagicCasterFront, &g_MagicThrowDirection, &axis) / 190 + 1;
    height = (-(rsin(effect->pos.pad) * 600) >> 12) * scale;
    rotation.vx = effect->angleX;
    rotation.vy = 0;
    rotation.vz = effect->angleZ;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy + height;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    direction.vx = 0;
    direction.vy = 0;
    direction.vz = 80;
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
    if (effect->frame >= 24) {
        THROW_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        THROW_MODEL->color = (effect->frame - 24) * 682;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(THROW_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= THROW_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->pos.pad += effect->velocity.pad;
        if (effect->frame == 18) {
            effect->pos.pad = 0;
        }
        effect->angleX += effect->spinX;
        effect->angleZ += effect->spinZ;
        effect->frame++;
    }
}

void MagicUpdateThrow(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    MagicThrowEffect* weapon;
    VECTOR unused;
    s32 speed;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        g_MagicThrowDirection.vx = g_MagicTargetPos.vx - g_MagicCasterPos.vx;
        g_MagicThrowDirection.vy = g_MagicTargetPos.vy - g_MagicCasterPos.vy;
        g_MagicThrowDirection.vz = g_MagicTargetPos.vz - g_MagicCasterPos.vz;
        speed = SquareRoot0(VectorNormal(&g_MagicThrowDirection, &g_MagicThrowDirection)) / 12;
        weapon = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawThrow)];
        weapon->pos = g_MagicCasterPos;
        weapon->velocity.vx = (speed * g_MagicThrowDirection.vx) >> 12;
        weapon->velocity.vy = (speed * g_MagicThrowDirection.vy) >> 12;
        weapon->velocity.vz = (speed * g_MagicThrowDirection.vz) >> 12;
        weapon->pos.pad = weapon->velocity.pad = 0xAA;
        g_MagicThrowLastPos.vx = weapon->pos.vx - weapon->velocity.vx;
        g_MagicThrowLastPos.vy = weapon->pos.vy - weapon->velocity.vy;
        g_MagicThrowLastPos.vz = weapon->pos.vz - weapon->velocity.vz;
    }
    if (effect->frame == 13) {
        BattleQueueTargetImpact(g_MagicFirstTarget);
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTargetPos), 0x1E4);
    }
    if (effect->frame >= THROW_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicUpdateSpinningThrow(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    MagicThrowEffect* weapon;
    VECTOR unused;
    s32 speed;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        g_MagicThrowDirection.vx = g_MagicTargetPos.vx - g_MagicCasterPos.vx;
        g_MagicThrowDirection.vy = g_MagicTargetPos.vy - g_MagicCasterPos.vy;
        g_MagicThrowDirection.vz = g_MagicTargetPos.vz - g_MagicCasterPos.vz;
        speed = SquareRoot0(VectorNormal(&g_MagicThrowDirection, &g_MagicThrowDirection)) / 18;
        weapon = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpinningThrow)];
        weapon->pos = g_MagicCasterPos;
        weapon->velocity.vx = (speed * g_MagicThrowDirection.vx) >> 12;
        weapon->velocity.vy = (speed * g_MagicThrowDirection.vy) >> 12;
        weapon->velocity.vz = (speed * g_MagicThrowDirection.vz) >> 12;
        weapon->pos.pad = weapon->velocity.pad = 0x71;
        weapon->angleX = weapon->spinX = rand() % 200 + 180;
        weapon->angleZ = weapon->spinZ = rand() % 150 + 160;
    }
    if (effect->frame == 18) {
        BattleQueueTargetImpact(g_MagicFirstTarget);
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTargetPos), 0x1E4);
    }
    if (effect->frame >= THROW_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicBeginAnimation(void) {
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
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateThrow)];
        break;
    case 1:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSpinningThrow)];
        break;
    }
    effect->pad1C = 0;
}
