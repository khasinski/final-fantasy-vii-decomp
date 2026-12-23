//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect cosmo.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

SPRITE_ANIM(1) g_CosmoSparkAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_CELL(32, SPRITE_TRANS, 5, 6, PAGE(1, 896, 0), getClut(128, 489)),
    },
};

SPRITE_ANIM(2) g_CosmoGlintAnim = {
    SPRITE_ANIM_MARK, 2, {
        SPRITE_CELL(64, SPRITE_TRANS | SPRITE_PALETTE(7), 1, 3, PAGE(1, 640, 256), getClut(112, 487)),
        SPRITE_CELL(64, SPRITE_TRANS | SPRITE_PALETTE(7), 0, 3, PAGE(1, 640, 256), getClut(112, 487)),
    },
};

SPRITE_ANIM_OF(2, 2) g_CosmoOrbHaloAnim = {
    SPRITE_ANIM_MARK, 2, {
        {0, 2, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 192, PAGE(1, 896, 0), getClut(128, 488), 32, 32, 64, 63),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_TRANS, 0, -32, 192, 192, PAGE(1, 896, 0), getClut(128, 488), 32, 32, 64,
                63),
        }},
        {0, 2, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 224, 192, PAGE(1, 896, 0), getClut(128, 488), 32, 31, 64, 63),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_TRANS, 0, -32, 224, 192, PAGE(1, 896, 0), getClut(128, 488), 32, 31, 64,
                63),
        }},
    },
};

// g_MagicBattleImpactFrameCount is its number of frames.
SPRITE_ANIM(8) g_CosmoBattleImpactAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_CELL(32, SPRITE_TRANS, 4, 4, PAGE(1, 896, 0), getClut(128, 484)),
        SPRITE_CELL(32, SPRITE_TRANS, 5, 4, PAGE(1, 896, 0), getClut(128, 484)),
        SPRITE_CELL(32, SPRITE_TRANS, 6, 4, PAGE(1, 896, 0), getClut(128, 484)),
        SPRITE_CELL(32, SPRITE_TRANS, 7, 4, PAGE(1, 896, 0), getClut(128, 484)),
        SPRITE_CELL(32, SPRITE_TRANS, 4, 5, PAGE(1, 896, 0), getClut(128, 484)),
        SPRITE_CELL(32, SPRITE_TRANS, 5, 5, PAGE(1, 896, 0), getClut(128, 484)),
        SPRITE_CELL(32, SPRITE_TRANS, 6, 5, PAGE(1, 896, 0), getClut(128, 484)),
        SPRITE_CELL(32, SPRITE_TRANS, 7, 5, PAGE(1, 896, 0), getClut(128, 484)),
    },
};
