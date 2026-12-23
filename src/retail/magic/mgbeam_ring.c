//! PSYQ=3.3 CC1=2.6.3
#include "mgbeam.h"

extern VECTOR g_MagicRingScale;
extern ModelRenderDesc g_MagicRing;
extern SVECTOR g_MagicRingAngles;

void MagicDrawRing(void) {
    MATRIX matrix;
    MATRIX view; // unused: left over, MagicDrawRing in onpa_ring.c puts the view of its ring there
    MagicBeamEffect* effect = CURRENT_EFFECT;

    RotMatrix(&g_MagicRingAngles, &matrix);
    MulMatrix0(&g_MagicHeading, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicRingScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == 7) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
