//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[2];
    s16 scale;
    s16 growth;
    s16 pad14[6];
} MagicIceEffect;

extern MagicIceEffect g_BattleEffectSlots[];
#define WAVE_MODEL ((ModelRenderDesc*)0x1F800000)

extern s32 g_MagicWaveModel[];

// A ring on the ground.
void MagicDrawWave(void) {
    SVECTOR angles;
    MATRIX matrix;
    VECTOR scale;
    MagicIceEffect* effect = CURRENT_EFFECT;
    s32 frame;

    angles.vx = -0x400;
    angles.vy = 0;
    angles.vz = 0;
    RotMatrixYXZ(&angles, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    WAVE_MODEL->model = g_MagicWaveModel;
    WAVE_MODEL->flags = 0x88;
    WAVE_MODEL->uvOffset = 0;
    WAVE_MODEL->color = 0;
    WAVE_MODEL->tpage = 0;
    WAVE_MODEL->clut = 0;
    frame = effect->frame;
    if (frame >= 4) {
        WAVE_MODEL->color = (frame - 4) << 9;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(WAVE_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 12) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->scale += effect->growth;
        effect->frame++;
    }
}
