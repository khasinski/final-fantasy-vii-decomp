//! PSYQ=3.3 CC1=2.6.3
#include "laser2.h"

extern Laser2BeamEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicMuzzle;
extern SpriteAnim g_MagicMuzzleFrames;

// The flash where the beams leave the caster.
void MagicDrawMuzzle(void) {
    MATRIX matrix;
    VECTOR scale = {0x1800, 0x1800, 0x1800};
    Laser2BeamEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    RotMatrixYXZ(&effect->vel, &matrix);
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicMuzzle.frameIndex = effect->frame % g_MagicMuzzleFrames.frameCount;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicMuzzle, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 8) {
            effect->state = EFFECT_DONE;
        }
    }
}
