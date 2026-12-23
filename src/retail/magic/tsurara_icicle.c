//! PSYQ=3.3 CC1=2.6.3
#include "tsurara.h"

extern VECTOR g_MagicIcicleScale;
extern ModelRenderDesc g_MagicIcicle;
extern s32* g_MagicIcicleModels[3];

// An icicle that drops, stops in the ground and keels over.
void MagicDrawIcicle(void) {
    MagicTsuraraEffect* effect = CURRENT_EFFECT;
    MATRIX matrix;
    MATRIX view; // unused: the view replaces the matrix in place
    SVECTOR rotation;

    rotation.vx = effect->pitch;
    rotation.vy = effect->yaw;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    ScaleMatrix(&matrix, &g_MagicIcicleScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicIcicle.model = g_MagicIcicleModels[effect->picture];
    g_MagicIcicle.color = effect->frame <= 16 ? 0x80 : (25 - effect->frame) << 4;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicIcicle, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->pos.vy < 100) {
            effect->velocity.vy += 50;
            effect->pos.vy += effect->velocity.vy;
        } else {
            effect->pitch += 64;
        }
        if (++effect->frame == 25) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
