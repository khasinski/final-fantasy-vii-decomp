//! PSYQ=3.3 CC1=2.6.3
#include "mgbeam.h"

extern SVECTOR g_MagicBeamAngles;
extern VECTOR g_MagicBeamScale;
extern ModelRenderDesc g_MagicBeam;

// One piece of a beam, which flies from the caster to the target (mgbeam: a ring, reito).
void MagicDrawBeam(void) {
    MATRIX matrix;
    MATRIX view; // unused: the view replaces the matrix in place
    MagicBeamEffect* effect = CURRENT_EFFECT;

    RotMatrix(&g_MagicBeamAngles, &matrix);
    MulMatrix0(&g_MagicHeading, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicBeamScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeam, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->frame++;
        if (effect->frame == 7) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
