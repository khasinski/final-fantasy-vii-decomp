//! PSYQ=3.3 CC1=2.6.3
#include "dragonn.h"

extern SpriteRenderDesc g_MagicCircle;
extern s32 g_MagicDisc[];
extern s32* g_MagicClosingRings[4];
extern s32* g_MagicOpeningRings[4];
extern s16 g_MagicRingFrames[RING_COUNT];
void BattleSetMatrixPosition(SVECTOR* pos, s32 depthBias, MATRIX* matrix);

// Grows, spins and shrinks again.
void MagicDrawCircle(void) {
    MagicDragonEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = effect->angle;
    RotMatrix(&rotation, &matrix);
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    BattleSetMatrixPosition(&effect->pos, -(effect->scale >> 2), &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicCircle, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 52) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angle += effect->spin;
        if (effect->frame < 12) {
            effect->scale += effect->growth;
        } else if (effect->frame >= 40) {
            effect->scale -= effect->fade;
        } else {
            effect->scale = effect->size;
        }
        effect->frame++;
    }
}

void MagicDrawDisc(void) {
    MagicDragonEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = effect->angle;
    RotMatrix(&rotation, &matrix);
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    BattleSetMatrixPosition(&effect->pos, -(effect->scale >> 2), &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicDisc;
    SCRATCH_MODEL->flags = MODEL_SEMI_TRANS;
    SCRATCH_MODEL->color = 0x80;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->tpage = 0x20;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 52) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angle += effect->spin;
        if (effect->frame < 12) {
            effect->scale += effect->growth;
        } else if (effect->frame >= 40) {
            effect->scale -= effect->fade;
        } else {
            effect->scale = effect->size;
        }
        effect->frame++;
    }
}

void MagicDrawClosingRing(void) {
    MagicDragonEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    s32 frame;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicClosingRings[effect->ring];
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    frame = effect->frame;
    if (frame < 8) {
        SCRATCH_MODEL->color = 0x1000 - (frame << 9);
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 12) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angle += effect->spin;
        effect->size -= effect->growth;
        if (effect->size < 0) {
            effect->size = 0;
        }
        effect->frame++;
    }
}

void MagicDrawOpeningRing(void) {
    MagicDragonEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    ModelRenderDesc* model;
    s32 frame;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    model = SCRATCH_MODEL;
    model->model = g_MagicOpeningRings[effect->ring];
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    frame = effect->frame;
    if (frame >= 4) {
        SCRATCH_MODEL->color = (frame - 4) << 9;
        if (SCRATCH_MODEL->color > 0x1000) {
            SCRATCH_MODEL->color = 0x1000;
        }
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(model, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 12) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angle += effect->spin;
        effect->size += effect->growth;
        effect->frame++;
    }
}

void MagicUpdateRings(void) {
    MagicDragonEffect* effect = CURRENT_EFFECT;
    MagicDragonEffect* ring;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == g_MagicRingFrames[effect->ring] && effect->ring < RING_COUNT) {
        if (effect->ring < 4) {
            ring = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClosingRing)];
            ring->pos = effect->pos;
            ring->angle = 0;
            ring->spin = effect->spin;
            ring->size = effect->size;
            ring->growth = effect->growth;
            ring->ring = effect->ring;
        } else {
            ring = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOpeningRing)];
            ring->pos = effect->pos;
            ring->angle = 0x200;
            ring->spin = effect->spin;
            ring->size = effect->scale;
            ring->growth = effect->fade;
            ring->ring = effect->ring - 4;
        }
        effect->ring++;
    }
    if (effect->frame == 55) {
        BattleQueueTargetImpact(g_MagicTarget);
    }
    if (effect->frame >= 60) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
