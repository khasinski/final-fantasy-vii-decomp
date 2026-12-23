//! PSYQ=3.3 CC1=2.6.3
#include "spark.h"

extern s32 g_MagicFlashModel[];
extern s32 g_MagicGlowModel[];
extern s32 g_MagicFlashScales[];

void MagicDrawFlash(void) {
    MagicSparkEffect* effect = CURRENT_EFFECT;
    s32 size = (effect->size * g_MagicFlashScales[effect->step]) >> 12;

    BattleSetBillboardMatrix(&effect->pos, (s16)size, -(size >> 4));
    SCRATCH_MODEL->model = g_MagicFlashModel;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 4) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->step++;
        effect->frame++;
    }
}

void MagicDrawGlow(void) {
    MagicSparkEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 2));
    SCRATCH_MODEL->model = g_MagicGlowModel;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    if (effect->frame >= 4) {
        SCRATCH_MODEL->color = (effect->frame - 4) * 0x400;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 8) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->growth;
        effect->growth -= effect->growth / 3;
        effect->frame++;
    }
}
