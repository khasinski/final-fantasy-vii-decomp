//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

extern TifaHitEffect g_BattleEffectSlots[];

extern s32 g_MagicFlashScales[];

// A short flash that faces the camera.
void MagicDrawFlash(void) {
    TifaHitEffect* effect = CURRENT_EFFECT;
    s32 size = (effect->scale * g_MagicFlashScales[effect->frame]) >> 12;

    BattleSetBillboardMatrix(&effect->pos, (s16)size, -(size >> 4));
    SET_MODEL_DESC(g_MagicFlashModel, MODEL_DEPTH_CUE | MODEL_SEMI_TRANS, 0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 4) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
