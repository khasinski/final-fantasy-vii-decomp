//! PSYQ=3.3 CC1=2.6.3
#include "queig.h"

extern s32 g_MagicWaveModel[];

// The wave around the rock; it spreads and sinks.
void MagicDrawWave(void) {
    SVECTOR rotation;
    SVECTOR unused;
    MATRIX matrix;
    VECTOR scale;
    MagicBreakEffect* effect = CURRENT_EFFECT;
    s32 size;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    size = (effect->radius << 11) / ROCK_RADIUS;
    scale.vy = 0x1000 - effect->frame * 0x155;
    scale.vx = size;
    scale.vz = size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    EFFECT_DESC->model = g_MagicWaveModel;
    EFFECT_DESC->flags = MODEL_SEMI_TRANS;
    EFFECT_DESC->uvOffset = 0;
    EFFECT_DESC->color = 0x80;
    EFFECT_DESC->tpage = 0x20;
    EFFECT_DESC->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(EFFECT_DESC, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 12) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->radius += effect->growth;
        effect->frame++;
    }
}
