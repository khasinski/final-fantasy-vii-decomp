//! PSYQ=3.3 CC1=2.6.3

#include "breath.h"

// A puff that leaves the mouth of the caster.
void MagicDrawPuff(void) {
    MagicBreathEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    VECTOR scale; // prepared but never used
    MATRIX* view;

    scale.vx = effect->speed;
    scale.vy = scale.vz = 0x4000;
    view = BattleSetBillboardMatrix(&effect->pos, 0x1800, 0);
    g_MagicPuff.frameIndex = effect->shape;
    if (view->t[2] > 0) {
        BattleAddDrawModePrim((u_long*)g_cDb->ot[view->t[2] >> 4], 0x20);
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame >> 1 == g_MagicPuffAnimation.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
