//! PSYQ=3.3 CC1=2.6.3
#include "berserk.h"

extern ModelRenderDesc g_MagicFlame;
extern SVECTOR g_MagicFlameRotation;

void MagicDrawFlame(void) {
    MagicBerserkEffect* effect = CURRENT_EFFECT;
    MATRIX matrix;
    VECTOR scale;
    SVECTOR unused[5];
    s32 picture;

    picture = effect->frame & 3;
    g_MagicFlame.uvOffset = (picture & 1) << 7;
    g_MagicFlame.tpage = (picture >> 1) | 0x20;
    g_MagicFlameRotation.vy = (effect->frame * 80) & 0xFFF;
    if (effect->frame < FADE_IN_FRAMES) {
        scale.vx = scale.vy = scale.vz = (effect->frame << 12) / FADE_IN_FRAMES;
    } else {
        scale.vx = scale.vy = scale.vz = 0x1000;
    }
    if (effect->frame < 12) {
        g_MagicFlame.color = 0x80;
    } else {
        g_MagicFlame.color = 0x80 - ((effect->frame - 12) << 7) / 10;
    }
    SetFarColor(0, 0, 0);
    RotMatrixYXZ(&g_MagicFlameRotation, &matrix);
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicFlame, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= 22) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
