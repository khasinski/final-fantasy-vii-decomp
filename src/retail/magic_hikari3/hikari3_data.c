//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect hikari3, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 832, 0)
#define PALETTE(row) getClut(128, 481 + (row))

extern SpriteAnim g_Hikari3ImpactExactAnim;

// g_MagicImpactFrameCount is its number of frames.
static SPRITE_ANIM(8) s_ImpactAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE, PALETTE(0)),
    },
};

s16 g_MagicFadeLevel = 0;
s16 g_MagicFadeStep = 0;
SpriteRenderDesc g_MagicImpactExact = {&g_Hikari3ImpactExactAnim, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicImpact = {(SpriteAnim*)&s_ImpactAnim, {64, 64, 64, SPRITE_POLY}};
