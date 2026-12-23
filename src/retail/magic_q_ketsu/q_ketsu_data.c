//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect q_ketsu.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 496 + (row))

// g_MagicImpactExactFrameCount is its number of frames.
static SPRITE_ANIM(6) s_DropAnim0 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 0, 0, PAGE(1, 896, 0), PALETTE(2), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 16, 0, PAGE(1, 896, 0), PALETTE(2), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 32, 0, PAGE(1, 896, 0), PALETTE(2), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 48, 0, PAGE(1, 896, 0), PALETTE(2), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 64, 0, PAGE(1, 896, 0), PALETTE(2), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 80, 0, PAGE(1, 896, 0), PALETTE(2), 16, 16, 16, 16),
    },
};

// g_MagicSwirlAnimation of the code
static SPRITE_ANIM(8) s_SwirlAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 128, 0, PAGE(1, 896, 0), PALETTE(3), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 144, 0, PAGE(1, 896, 0), PALETTE(3), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 160, 0, PAGE(1, 896, 0), PALETTE(3), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 176, 0, PAGE(1, 896, 0), PALETTE(3), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 192, 0, PAGE(1, 896, 0), PALETTE(3), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 208, 0, PAGE(1, 896, 0), PALETTE(3), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 224, 0, PAGE(1, 896, 0), PALETTE(3), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 240, 0, PAGE(1, 896, 0), PALETTE(3), 16, 15, 16, 16),
    },
};

// g_MagicSoulAnimation of the code
static SPRITE_ANIM(1) s_SoulAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 0, PAGE(1, 960, 0), PALETTE(0), 64, 64, 64, 64),
    },
};

// g_MagicImpactFrameCount is its number of frames.
static SPRITE_ANIM(8) s_ImpactAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 0, PAGE(1, 832, 0), PALETTE(1), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 0, PAGE(1, 832, 0), PALETTE(1), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 0, PAGE(1, 832, 0), PALETTE(1), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 0, PAGE(1, 832, 0), PALETTE(1), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 0, PAGE(1, 832, 0), PALETTE(1), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 0, PAGE(1, 832, 0), PALETTE(1), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 0, PAGE(1, 832, 0), PALETTE(1), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 0, PAGE(1, 832, 0), PALETTE(1), 32, 31, 32, 32),
    },
};

SpriteRenderDesc g_MagicImpact = {(SpriteAnim*)&s_ImpactAnim, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicDrop = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicDropAnimations[2] = {(SpriteAnim*)&s_DropAnim0, (SpriteAnim*)&s_SwirlAnim};
SpriteRenderDesc g_MagicSwirl = {(SpriteAnim*)&s_SwirlAnim, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicImpactExact = {(SpriteAnim*)&s_DropAnim0, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicSoul = {(SpriteAnim*)&s_SoulAnim, {128, 128, 128, SPRITE_POLY}};
s16 g_MagicOrbColor = 0;
VECTOR g_MagicOrbScale = {0x3000, 0x3000, 0x3000};
