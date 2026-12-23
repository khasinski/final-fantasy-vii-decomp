//! PSYQ=3.3 CC1=2.6.3
#include "break.h"

// A whirl turns around the target, a pillar stands up in it, and a ring runs away over the ground.
#define PILLAR_FRAME 15
#define HIT_FRAME 20

#define WHIRL_FRAMES 15
#define WHIRL_FADE_FRAMES 10
#define WHIRL_LENGTH (WHIRL_FRAMES + WHIRL_FADE_FRAMES)
#define PILLAR_FADE_IN 5
#define PILLAR_HOLD_FRAMES 15
#define PILLAR_FADE_OUT 10
#define RING_FRAMES 20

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

void MagicDrawWhirl(void) {
    MagicPillarEffect* effect = CURRENT_EFFECT;
    MATRIX* matrix = SCRATCH_MATRIX;
    VECTOR* scale = SCRATCH_SCALE;
    s32 frame;

    scale->vx = scale->vz = ((effect->frame * 0x350 / WHIRL_LENGTH + 0x100) * effect->radius) >> 12;
    scale->vy = ((effect->frame * 0x380 / WHIRL_LENGTH) * effect->radius) >> 12;
    if (scale->vx > 0x7FFF) {
        scale->vz = 0x7FFF; // the original leaves vx as it is
    }
    if (scale->vy > 0x7FFF) {
        scale->vy = 0x7FFF;
    }
    frame = effect->frame;
    if (frame < WHIRL_FRAMES) {
        g_MagicWhirl.color = 0x80;
    } else {
        frame -= WHIRL_FRAMES;
        if (frame < WHIRL_FADE_FRAMES) {
            g_MagicWhirl.color = -(frame << 7) / WHIRL_FADE_FRAMES + 0x80;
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
    if (frame < PILLAR_FADE_IN) {
        g_MagicPillar.flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        g_MagicPillar.color = -(frame << 12) / PILLAR_FADE_IN + 0x1000;
    } else {
        frame -= PILLAR_FADE_IN;
        if (frame < PILLAR_HOLD_FRAMES) {
            g_MagicPillar.flags = MODEL_DEPTH_CUE;
            g_MagicPillar.color = 0;
        } else {
            frame -= PILLAR_HOLD_FRAMES;
            if (frame < PILLAR_FADE_OUT) {
                g_MagicPillar.flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
                g_MagicPillar.color = (frame << 12) / PILLAR_FADE_OUT;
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

    size = ((effect->frame * 0x1100 / RING_FRAMES + 0x400) * effect->radius) >> 12;
    if (size > 0x7FFF) {
        size = 0x7FFF;
    }
    g_MagicRingMatrix.m[0][0] = g_MagicRingMatrix.m[2][2] = size;
    g_MagicRingMatrix.t[0] = effect->pos.vx;
    g_MagicRingMatrix.t[2] = effect->pos.vz;
    frame = effect->frame;
    if (frame < 0) {
        g_MagicRing.color = 0;
    } else if (frame < RING_FRAMES) {
        g_MagicRing.color = (frame << 12) / RING_FRAMES;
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
    if (effect->frame == PILLAR_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPillar)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = 0;
        child->pos.vz = effect->pos.vz;
        child->radius = effect->radius;
    }
    if (effect->frame == HIT_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = 0;
        child->pos.vz = effect->pos.vz;
        child->radius = effect->radius;
    }
    if (effect->frame == HIT_FRAME) {
        BattleQueueTargetImpact(effect->startFrame);
    }
    if (effect->frame == HIT_FRAME) {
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
