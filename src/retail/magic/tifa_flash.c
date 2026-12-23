//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 padE[9];
} MagicSpriteEffect;

extern MagicSpriteEffect g_BattleEffectSlots[];
#define FLASH_MODEL ((ModelRenderDesc*)0x1F800000)

extern s32 g_MagicFlashModel[];
extern s32 g_MagicFlashScales[];

void MagicDrawFlash(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    s32 size = (effect->scale * g_MagicFlashScales[effect->frame]) >> 12;

    BattleSetBillboardMatrix(&effect->pos, (s16)size, -(size >> 4));
    FLASH_MODEL->model = g_MagicFlashModel;
    FLASH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    FLASH_MODEL->uvOffset = 0;
    FLASH_MODEL->color = 0;
    FLASH_MODEL->tpage = 0;
    FLASH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(FLASH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 4) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
