//! PSYQ=3.3 CC1=2.6.3
#include "spark.h"

extern s32 g_MagicFlashModel[];
extern s32 g_MagicGlowModel[];
extern s32 g_MagicFlashScales[];

void MagicDrawFlash(void) {
    MagicSparkEffect* effect = CURRENT_EFFECT;
    s32 size = (effect->size * g_MagicFlashScales[effect->step]) >> 12;

    BattleSetBillboardMatrix(&effect->pos, (s16)size, -(size >> 4));
    SPARK_MODEL->model = g_MagicFlashModel;
    SPARK_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SPARK_MODEL->uvOffset = 0;
    SPARK_MODEL->color = 0;
    SPARK_MODEL->tpage = 0;
    SPARK_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SPARK_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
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
    SPARK_MODEL->model = g_MagicGlowModel;
    SPARK_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SPARK_MODEL->uvOffset = 0;
    SPARK_MODEL->color = 0;
    SPARK_MODEL->tpage = 0;
    SPARK_MODEL->clut = 0;
    if (effect->frame >= 4) {
        SPARK_MODEL->color = (effect->frame - 4) * 0x400;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(SPARK_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 8) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->growth;
        effect->growth -= effect->growth / 3;
        effect->frame++;
    }
}
