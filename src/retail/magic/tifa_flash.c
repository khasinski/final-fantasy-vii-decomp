//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

extern TifaHitEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicBlast;

extern s32 g_MagicFlashScales[];

extern s32 g_MagicGlintScales[];

void MagicDrawBlast(void) {
    TifaHitEffect* effect = CURRENT_EFFECT;

    g_MagicBlast.frameIndex = effect->frame | SPRITE_CLUT_BIAS;
    g_MagicBlast.clutBias = effect->palette << 6;
    BattleSetBillboardMatrix(&effect->pos, effect->scale, -(effect->scale >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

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

// The same model as the flash, only two frames long.
void MagicDrawGlint(void) {
    TifaHitEffect* effect = CURRENT_EFFECT;
    s32 size = (effect->scale * g_MagicGlintScales[effect->frame]) >> 12;

    BattleSetBillboardMatrix(&effect->pos, (s16)size, -(size >> 4));
    SET_MODEL_DESC(g_MagicFlashModel, MODEL_DEPTH_CUE | MODEL_SEMI_TRANS, 0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 2) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
