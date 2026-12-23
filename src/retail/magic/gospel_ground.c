//! PSYQ=3.3 CC1=2.6.3
#include "gospel.h"

extern ModelRenderDesc g_MagicFlare;
extern MATRIX g_MagicFlareMatrix;

// Flies the way of its angles and fades there.
void MagicDrawFlare(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
    s32 frame;
    s32 amount;

    frame = effect->frame;
    if (frame < 10) {
        amount = frame * 0x1000 / 10;
        g_MagicFlareMatrix.t[0] = effect->pos.vx + (effect->angles.vx * amount >> 12);
        g_MagicFlareMatrix.t[1] = effect->pos.vy + (effect->angles.vy * amount >> 12);
        g_MagicFlareMatrix.t[2] = effect->pos.vz + (effect->angles.vz * amount >> 12);
        g_MagicFlare.color = 0;
    } else if ((frame -= 10) < 5) {
        amount = frame * 0x1000 / 5;
        g_MagicFlareMatrix.t[0] = effect->pos.vx + effect->angles.vx;
        g_MagicFlareMatrix.t[1] = effect->pos.vy + effect->angles.vy;
        g_MagicFlareMatrix.t[2] = effect->pos.vz + effect->angles.vz;
        g_MagicFlare.color = amount;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicFlareMatrix.m[0][0] = g_MagicFlareMatrix.m[1][1] = g_MagicFlareMatrix.m[2][2] = effect->size;
    SetRotMatrix(&g_MagicFlareMatrix);
    SetTransMatrix(&g_MagicFlareMatrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicFlare, &g_cDb->otFront[1], 0, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
