//! PSYQ=3.3 CC1=2.6.3
// Descriptors and settings of the effect whirl.
#include "../magic/effect_data.h"

extern s32 g_WhirlFunnelTopModel[]; // g_MagicFunnelTopModel of the code

s32 g_MagicRibbonFrame = 0;
BattleSpriteDesc g_MagicSparkSprite = {
    -24, -24, 0, 0, 47, 47, 128, 128, 128, SPRITE_POLY_TRANS, TPAGE(0, 1, 768, 0), getClut(128, 480),
};
ModelRenderDesc g_MagicFunnel = {g_WhirlFunnelTopModel, MODEL_SEMI_TRANS, 0, 128, TPAGE(0, 1, 0, 0), 0};
