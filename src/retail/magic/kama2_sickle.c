//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR turn;
    s16 pad14;
    s16 phase;
    s16 phaseStep;
    s16 radius;
    s16 pad1C[2];
} MagicSickleEffect;

#ifndef SICKLE_FLAGS
#define SICKLE_FLAGS 0
#define SICKLE_COLOR 128
#endif

extern MagicSickleEffect g_BattleEffectSlots[];
extern s32 g_MagicSickleModel[];
extern VECTOR g_MagicSickleScale;

// Half a circle round the middle between the caster and the target, in 35 frames.
void MagicDrawSickle(void) {
    MATRIX matrix;
    MATRIX view;
    ModelRenderDesc desc = {g_MagicSickleModel, SICKLE_FLAGS, 0, SICKLE_COLOR, 32, 0};
    SVECTOR rotation;
    SVECTOR offset;
    s32 flag;
    MagicSickleEffect* effect = CURRENT_EFFECT;

    offset.vx = (rsin((effect->phase << 12) / 35 + 2048) * effect->radius) >> 12;
    offset.vz = (rcos((effect->phase << 12) / 35 + 2048) * effect->radius) >> 12;
    offset.vy = 0;
    RotMatrixYXZ(&effect->turn, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    RotTransSV(&offset, &offset, &flag);
    rotation.vx = 0;
    rotation.vy = effect->frame << 10;
    rotation.vz = effect->turn.vz;
    RotMatrixZYX(&rotation, &matrix);
    RotMatrixY(effect->turn.vy, &matrix);
    ScaleMatrix(&matrix, &g_MagicSickleScale);
    matrix.t[0] = offset.vx;
    matrix.t[1] = offset.vy;
    matrix.t[2] = offset.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    if (SICKLE_FLAGS & MODEL_DEPTH_CUE) {
        SetFarColor(0, 0, 0);
    }
    g_MagicPrimBuffer = BattleModelAddPrims(&desc, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->phase += effect->phaseStep;
        if (++effect->frame == 35) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
