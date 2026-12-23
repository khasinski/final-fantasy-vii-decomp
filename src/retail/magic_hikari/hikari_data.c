//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect hikari, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 832, 0)
#define PALETTE(row) getClut(128, 481 + (row))

extern SpriteAnim g_HikariImpactExactAnim;

// g_MagicImpactFrameCount is its number of frames.
static SPRITE_ANIM(8) s_ImpactAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_PLAIN_ROW_64(SPRITE_TRANS, 0, PAGE, PALETTE(0)),
        SPRITE_PLAIN_ROW_64(SPRITE_TRANS, 1, PAGE, PALETTE(0)),
    },
};

SpriteRenderDesc g_MagicImpactExact = {&g_HikariImpactExactAnim, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicImpact = {(SpriteAnim*)&s_ImpactAnim, {128, 128, 128, SPRITE_POLY}};
