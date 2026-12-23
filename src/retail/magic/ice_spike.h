#ifndef MAGIC_ICE_SPIKE_H
#define MAGIC_ICE_SPIKE_H

// The spikes of ice of brizag and brizag2. `effect` has another type in each of them.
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

#endif
