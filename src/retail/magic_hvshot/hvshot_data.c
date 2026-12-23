//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect hvshot, after its pictures and models.
#include "../magic/effect_data.h"

extern s32 g_HvshotChargeModel[];

MATRIX g_MagicChargeMatrix = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, -180}};
ModelRenderDesc g_MagicCharge = {g_HvshotChargeModel, 0, 0, 128, TPAGE(0, 0, 0, 0), 0};
SVECTOR g_MagicChargeRotation1 = {0, 0, 0};
SVECTOR g_MagicChargeRotation2 = {0, 0, 0};
// not used
s32* g_MagicUnusedModel = &g_HvshotChargeModel[1];
VECTOR g_MagicChargeScale = {0x1200, 0x1200, 0x1200};
BattleSpriteDesc g_MagicSparks[3] = {
    {-16, -16, 128, 0, 32, 32, 128, 128, 128, SPRITE_POLY_TRANS, TPAGE(0, 1, 768, 0), getClut(128, 480)},
    {-12, -12, 128, 32, 24, 24, 128, 128, 128, SPRITE_POLY_TRANS, TPAGE(0, 1, 768, 0), getClut(128, 480)},
    {-8, -8, 128, 56, 16, 16, 128, 128, 128, SPRITE_POLY_TRANS, TPAGE(0, 1, 768, 0), getClut(128, 480)},
};
BattleSpriteDesc g_MagicDebris[3] = {
    {-16, -16, 160, 0, 32, 32, 128, 128, 128, SPRITE_POLY, TPAGE(0, 1, 768, 0), getClut(128, 481)},
    {-12, -12, 152, 32, 24, 24, 128, 128, 128, SPRITE_POLY, TPAGE(0, 1, 768, 0), getClut(128, 481)},
    {-8, -8, 144, 56, 16, 16, 128, 128, 128, SPRITE_POLY, TPAGE(0, 1, 768, 0), getClut(128, 481)},
};
BattleSpriteDesc g_MagicDust[3] = {
    {-16, -16, 128, 0, 32, 32, 128, 128, 128, SPRITE_POLY_TRANS, TPAGE(0, 1, 768, 0), getClut(128, 480)},
    {-12, -12, 128, 32, 24, 24, 128, 128, 128, SPRITE_POLY_TRANS, TPAGE(0, 1, 768, 0), getClut(128, 480)},
    {-8, -8, 128, 56, 16, 16, 128, 128, 128, SPRITE_POLY_TRANS, TPAGE(0, 1, 768, 0), getClut(128, 480)},
};
