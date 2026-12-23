//! PSYQ=3.3 CC1=2.6.3
#include "brizag_spike.h"

// The spikes of ice of brizag and brizag2.
#define SPIKE_MODEL ((ModelRenderDesc*)0x1F800000)
#define SPIKE_FADE_FRAMES 6

extern s32 g_MagicSpikeModel[];

// The spike points at the target and stands back from it by its length.
#define PLACE_SPIKE()                                                                                                  \
    angles.vx = effect->angles[0];                                                                                     \
    angles.vy = effect->angles[1];                                                                                     \
    angles.vz = 0;                                                                                                     \
    RotMatrixYXZ(&angles, &matrix);                                                                                    \
    back.vx = 0;                                                                                                       \
    back.vy = -effect->length;                                                                                         \
    back.vz = 0;                                                                                                       \
    ApplyMatrix(&matrix, &back, (VECTOR*)matrix.t);                                                                    \
    matrix.t[0] += effect->pos.vx;                                                                                     \
    matrix.t[1] += effect->pos.vy;                                                                                     \
    matrix.t[2] += effect->pos.vz;                                                                                     \
    scale.vx = scale.vy = scale.vz = effect->scale;                                                                    \
    ScaleMatrix(&matrix, &scale);                                                                                      \
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);                                                                \
    SetRotMatrix(&matrix);                                                                                             \
    SetTransMatrix(&matrix)

// Brings it closer until it touches.
#define PUSH_SPIKE()                                                                                                   \
    effect->length -= effect->speed;                                                                                   \
    if (effect->length < 0) {                                                                                          \
        effect->length = 0;                                                                                            \
    }

// Pushed in from outside, and gone at once.
void MagicDrawSpike(void) {
    SVECTOR angles;
    SVECTOR facing; // unused, like `turn`: left over, MagicDrawGem in sailess.c moves its model by them
    SVECTOR back;
    MATRIX matrix;
    MATRIX turn;
    VECTOR scale;
    MagicIceEffect* effect = CURRENT_EFFECT;

    PLACE_SPIKE();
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
        PUSH_SPIKE();
        effect->frame++;
    }
}

// Fades for its last six frames.
void MagicDrawFadingSpike(void) {
    SVECTOR angles;
    SVECTOR facing; // unused, like `turn`: left over, MagicDrawGem in sailess.c moves its model by them
    SVECTOR back;
    MATRIX matrix;
    MATRIX turn;
    VECTOR scale;
    MagicIceEffect* effect = CURRENT_EFFECT;
    s16 level;

    PLACE_SPIKE();
    level = 0x80;
    SPIKE_MODEL->model = g_MagicSpikeModel;
    SPIKE_MODEL->flags = MODEL_SEMI_TRANS;
    SPIKE_MODEL->uvOffset = 0;
    SPIKE_MODEL->color = level;
    SPIKE_MODEL->tpage = 0x20;
    SPIKE_MODEL->clut = 0;
    if (effect->frame >= effect->duration) {
        SPIKE_MODEL->color = level - (effect->frame - effect->duration) * 21;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(SPIKE_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->duration + SPIKE_FADE_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        PUSH_SPIKE();
        effect->frame++;
    }
}
