//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos; // pad: how fast it bounces up from the target
    SVECTOR velocity;
    s16 angle;
    s16 spin;
    s16 pad18;
    s16 pad1A;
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

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);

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
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    offset.vx = 0;
    offset.vy = 0;
    offset.vz = 380;
    ApplyMatrixLV(&matrix, &offset, &offset);
    matrix.t[0] += offset.vx;
    matrix.t[1] += offset.vy;
    matrix.t[2] += offset.vz;
    SetTransMatrix(&matrix);
    THROW_MODEL->model = g_MagicWeaponResource;
    THROW_MODEL->flags = MODEL_DEPTH_CUE;
    THROW_MODEL->uvOffset = 0;
    THROW_MODEL->color = 0;
    THROW_MODEL->tpage = 0;
    THROW_MODEL->clut = 0;
    if (effect->frame >= 22) {
        THROW_MODEL->flags = MODEL_DEPTH_CUE | 8;
        THROW_MODEL->color = (effect->frame - 22) * 512;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(THROW_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= THROW_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 6) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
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
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    offset.vx = 0;
    offset.vy = 0;
    offset.vz = 0;
    ApplyMatrixLV(&matrix, &offset, &offset);
    matrix.t[0] += offset.vx;
    matrix.t[1] += offset.vy;
    matrix.t[2] += offset.vz;
    SetTransMatrix(&matrix);
    THROW_MODEL->model = g_MagicWeaponResource;
    THROW_MODEL->flags = MODEL_DEPTH_CUE;
    THROW_MODEL->uvOffset = 0;
    THROW_MODEL->color = 0;
    THROW_MODEL->tpage = 0;
    THROW_MODEL->clut = 0;
    if (effect->frame >= 6) {
        THROW_MODEL->flags = MODEL_DEPTH_CUE | 8;
        THROW_MODEL->color = (effect->frame - 6) * 170;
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
    VECTOR unused;
    s32 speed;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        g_MagicThrowDirection.vx = g_MagicTargetPos.vx - g_MagicCasterPos.vx;
        g_MagicThrowDirection.vy = g_MagicTargetPos.vy - g_MagicCasterPos.vy;
        g_MagicThrowDirection.vz = g_MagicTargetPos.vz - g_MagicCasterPos.vz;
        speed = SquareRoot0(VectorNormal(&g_MagicThrowDirection, &g_MagicThrowDirection)) / 6;
        weapon = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStab)];
        weapon->pos = g_MagicCasterPos;
        weapon->velocity.vx = (speed * g_MagicThrowDirection.vx) >> 12;
        weapon->velocity.vy = (speed * g_MagicThrowDirection.vy) >> 12;
        weapon->velocity.vz = (speed * g_MagicThrowDirection.vz) >> 12;
    }
    if (effect->frame == 6) {
        BattleQueueTargetImpact(g_MagicFirstTarget);
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTargetPos), 0x32);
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
        speed = SquareRoot0(VectorNormal(&g_MagicThrowDirection, &g_MagicThrowDirection)) / 5;
        weapon = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpinningThrow)];
        weapon->pos = g_MagicCasterPos;
        weapon->pos.pad = -12;
        weapon->velocity.vx = (speed * g_MagicThrowDirection.vx) >> 12;
        weapon->velocity.vy = (speed * g_MagicThrowDirection.vy) >> 12;
        weapon->velocity.vz = (speed * g_MagicThrowDirection.vz) >> 12;
        weapon->angle = 0;
        weapon->spin = 800;
    }
    if (effect->frame == 5) {
        BattleQueueTargetImpact(g_MagicFirstTarget);
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTargetPos), 0x32);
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
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateStab)];
        break;
    case 1:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSpinningThrow)];
        break;
    }
    effect->pad1C = 0;
}
