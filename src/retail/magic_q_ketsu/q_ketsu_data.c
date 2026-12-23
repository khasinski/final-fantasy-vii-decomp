//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect q_ketsu.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 496 + (row))

// g_MagicImpactExactFrameCount is its number of frames.
static SPRITE_ANIM(6) s_DropAnim0 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_CELL(16, SPRITE_TRANS, 0, 0, PAGE(1, 896, 0), PALETTE(2)),
        SPRITE_CELL(16, SPRITE_TRANS, 1, 0, PAGE(1, 896, 0), PALETTE(2)),
        SPRITE_CELL(16, SPRITE_TRANS, 2, 0, PAGE(1, 896, 0), PALETTE(2)),
        SPRITE_CELL(16, SPRITE_TRANS, 3, 0, PAGE(1, 896, 0), PALETTE(2)),
        SPRITE_CELL(16, SPRITE_TRANS, 4, 0, PAGE(1, 896, 0), PALETTE(2)),
        SPRITE_CELL(16, SPRITE_TRANS, 5, 0, PAGE(1, 896, 0), PALETTE(2)),
    },
};

// g_MagicSwirlAnimation of the code
static SPRITE_ANIM(8) s_SwirlAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_CELL(16, SPRITE_TRANS, 8, 0, PAGE(1, 896, 0), PALETTE(3)),
        SPRITE_CELL(16, SPRITE_TRANS, 9, 0, PAGE(1, 896, 0), PALETTE(3)),
        SPRITE_CELL(16, SPRITE_TRANS, 10, 0, PAGE(1, 896, 0), PALETTE(3)),
        SPRITE_CELL(16, SPRITE_TRANS, 11, 0, PAGE(1, 896, 0), PALETTE(3)),
        SPRITE_CELL(16, SPRITE_TRANS, 12, 0, PAGE(1, 896, 0), PALETTE(3)),
        SPRITE_CELL(16, SPRITE_TRANS, 13, 0, PAGE(1, 896, 0), PALETTE(3)),
        SPRITE_CELL(16, SPRITE_TRANS, 14, 0, PAGE(1, 896, 0), PALETTE(3)),
        SPRITE_CELL(16, SPRITE_TRANS, 15, 0, PAGE(1, 896, 0), PALETTE(3)),
    },
};

// g_MagicSoulAnimation of the code
static SPRITE_ANIM(1) s_SoulAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_CELL(64, SPRITE_TRANS, 0, 0, PAGE(1, 960, 0), PALETTE(0)),
    },
};

// g_MagicImpactFrameCount is its number of frames.
static SPRITE_ANIM(8) s_ImpactAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_32(SPRITE_TRANS, 0, PAGE(1, 832, 0), PALETTE(1)),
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
