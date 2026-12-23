//! PSYQ=3.3 CC1=2.6.3
#include "suna.h"

extern s16 g_MagicConeLevel;
extern VECTOR g_MagicConeScale;
extern ModelRenderDesc g_MagicCone;

void MagicDrawCone(void) {
    MATRIX matrix;
    MATRIX view;
    MagicPollenEffect* effect = CURRENT_EFFECT;

    effect->velocity.vx = -effect->frame << 7;
    RotMatrixYXZ(&effect->velocity, &matrix);
    g_MagicConeScale.vy = effect->scale;
    g_MagicConeScale.vx = g_MagicConeScale.vz = (effect->speed + 256) * 26;
    ScaleMatrix(&matrix, &g_MagicConeScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicCone.color = g_MagicConeLevel << 4;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCone, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->speed += 8;
        if (effect->frame < 8) {
            g_MagicConeLevel++;
        }
        if (effect->frame >= 46) {
            g_MagicConeLevel--;
        }
        if (++effect->frame == 53) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
