//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angles[2];
    s16 scale;
    s16 pad12;
    s16 length;
    s16 speed;
    s16 duration;
    s16 pad1A[3];
} MagicIceEffect;

extern MagicIceEffect g_BattleEffectSlots[];
#define SPIKE_MODEL ((ModelRenderDesc*)0x1F800000)

extern s32 g_MagicSpikeModel[];

// Pushed in from outside, and gone at once.
void MagicDrawSpike(void) {
    SVECTOR angles;
    SVECTOR unused1;
    SVECTOR back;
    MATRIX matrix;
    MATRIX unused2;
    VECTOR scale;
    MagicIceEffect* effect = CURRENT_EFFECT;

    angles.vx = effect->angles[0];
    angles.vy = effect->angles[1];
    angles.vz = 0;
    RotMatrixYXZ(&angles, &matrix);
    back.vx = 0;
    back.vy = -effect->length;
    back.vz = 0;
    ApplyMatrix(&matrix, &back, (VECTOR*)matrix.t);
    matrix.t[0] += effect->pos.vx;
    matrix.t[1] += effect->pos.vy;
    matrix.t[2] += effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SPIKE_MODEL->model = g_MagicSpikeModel;
    SPIKE_MODEL->flags = MODEL_SEMI_TRANS;
    SPIKE_MODEL->color = 0x80;
    SPIKE_MODEL->uvOffset = 0;
    SPIKE_MODEL->tpage = 0x20;
    SPIKE_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SPIKE_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->length -= effect->speed;
        if (effect->length < 0) {
            effect->length = 0;
        }
        effect->frame++;
    }
}

// Fades for its last six frames.
void MagicDrawFadingSpike(void) {
    SVECTOR angles;
    SVECTOR unused1;
    SVECTOR back;
    MATRIX matrix;
    MATRIX unused2;
    VECTOR scale;
    MagicIceEffect* effect = CURRENT_EFFECT;
    s32 level;

    angles.vx = effect->angles[0];
    angles.vy = effect->angles[1];
    angles.vz = 0;
    RotMatrixYXZ(&angles, &matrix);
    back.vx = 0;
    back.vy = -effect->length;
    back.vz = 0;
    ApplyMatrix(&matrix, &back, (VECTOR*)matrix.t);
    matrix.t[0] += effect->pos.vx;
    matrix.t[1] += effect->pos.vy;
    matrix.t[2] += effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SPIKE_MODEL->model = g_MagicSpikeModel;
    SPIKE_MODEL->flags = MODEL_SEMI_TRANS;
    SPIKE_MODEL->uvOffset = 0;
    SPIKE_MODEL->color = level = 0x80;
    SPIKE_MODEL->tpage = 0x20;
    SPIKE_MODEL->clut = 0;
    if (effect->frame >= effect->duration) {
        SPIKE_MODEL->color = level - (effect->frame - effect->duration) * 21;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(SPIKE_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->duration + 6) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->length -= effect->speed;
        if (effect->length < 0) {
            effect->length = 0;
        }
        effect->frame++;
    }
}
