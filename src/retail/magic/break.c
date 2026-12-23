//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define SCRATCH_MATRIX ((MATRIX*)0x1F800000)
#define SCRATCH_SCALE ((VECTOR*)0x1F800020)

typedef struct {
    s16 startFrame; // of the whole effect: its target
    s16 frame;
    SVECTOR pos;
    s16 radius;
    s16 padE[9];
} MagicPillarEffect;

extern MagicPillarEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicWhirlRotation;
extern ModelRenderDesc g_MagicWhirl;
extern ModelRenderDesc g_MagicPillar;
extern MATRIX g_MagicPillarMatrix;
extern MATRIX g_MagicRingMatrix;
extern ModelRenderDesc g_MagicRing;
extern u_long g_MagicTexture[];

s32 BattleGetTargetRadius(s32 target);

void MagicDrawWhirl(void) {
    MagicPillarEffect* effect = CURRENT_EFFECT;
    MATRIX* matrix = SCRATCH_MATRIX;
    VECTOR* scale = SCRATCH_SCALE;
    s32 frame;

    scale->vx = scale->vz = ((effect->frame * 0x350 / 25 + 0x100) * effect->radius) >> 12;
    scale->vy = ((effect->frame * 0x380 / 25) * effect->radius) >> 12;
    if (scale->vx > 0x7FFF) {
        scale->vz = 0x7FFF;
    }
    if (scale->vy > 0x7FFF) {
        scale->vy = 0x7FFF;
    }
    frame = effect->frame;
    if (frame < 15) {
        g_MagicWhirl.color = 0x80;
    } else {
        frame -= 15;
        if (frame < 10) {
            g_MagicWhirl.color = -(frame << 7) / 10 + 0x80;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    RotMatrixYXZ(&g_MagicWhirlRotation, matrix);
    matrix->t[0] = effect->pos.vx;
    matrix->t[1] = effect->pos.vy;
    matrix->t[2] = effect->pos.vz;
    ScaleMatrix(matrix, scale);
    CompMatrix(&g_BattleWorldView.m, matrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWhirl, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        g_MagicWhirlRotation.vy -= 0xC0;
        effect->frame++;
    }
}

void MagicDrawPillar(void) {
    MagicPillarEffect* effect = CURRENT_EFFECT;
    MATRIX* matrix = SCRATCH_MATRIX;
    VECTOR* scale = SCRATCH_SCALE;
    s32 frame;
    s32 size;

    frame = effect->frame;
    if (frame < 5) {
        g_MagicPillar.flags = 0x88;
        g_MagicPillar.color = -(frame << 12) / 5 + 0x1000;
    } else {
        frame -= 5;
        if (frame < 15) {
            g_MagicPillar.flags = 0x80;
            g_MagicPillar.color = 0;
        } else {
            frame -= 15;
            if (frame < 10) {
                g_MagicPillar.flags = 0x88;
                g_MagicPillar.color = (frame << 12) / 10;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    size = (effect->radius * 3) >> 4;
    if (size > 0x7FFF) {
        size = 0x7FFF;
    }
    scale->vx = scale->vy = scale->vz = size;
    g_MagicPillarMatrix.t[0] = effect->pos.vx;
    g_MagicPillarMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicPillarMatrix, matrix);
    ScaleMatrix(matrix, scale);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicPillar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawRing(void) {
    MagicPillarEffect* effect = CURRENT_EFFECT;
    MATRIX* matrix = SCRATCH_MATRIX;
    s32 frame;
    s32 size;

    size = ((effect->frame * 0x1100 / 20 + 0x400) * effect->radius) >> 12;
    if (size > 0x7FFF) {
        size = 0x7FFF;
    }
    g_MagicRingMatrix.m[0][0] = g_MagicRingMatrix.m[2][2] = size;
    g_MagicRingMatrix.t[0] = effect->pos.vx;
    g_MagicRingMatrix.t[2] = effect->pos.vz;
    frame = effect->frame;
    if (frame < 0) {
        g_MagicRing.color = 0;
    } else if (frame < 20) {
        g_MagicRing.color = (frame << 12) / 20;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    SetFarColor(0, 0, 0);
    CompMatrix(&g_BattleWorldView.m, &g_MagicRingMatrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicUpdatePillar(void) {
    MagicPillarEffect* effect = CURRENT_EFFECT;
    MagicPillarEffect* child;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWhirl)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = 0;
        child->pos.vz = effect->pos.vz;
        child->radius = effect->radius;
    }
    if (effect->frame == 15) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPillar)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = 0;
        child->pos.vz = effect->pos.vz;
        child->radius = effect->radius;
    }
    if (effect->frame == 20) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = 0;
        child->pos.vz = effect->pos.vz;
        child->radius = effect->radius;
    }
    if (effect->frame == 20) {
        BattleQueueTargetImpact(effect->startFrame);
    }
    if (effect->frame == 20) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnPillar(s32 target, s32 caster) {
    MagicPillarEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePillar)];

    effect->startFrame = target;
    effect->radius = BattleGetTargetRadius(target) / 2;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
}
