//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect tan.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 481 + (row))

// g_MagicImpactExactFrameCount is its number of frames.
SPRITE_ANIM(8) g_TanImpactExactAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_PLAIN_CELL(32, SPRITE_TRANS, 0, 0, PAGE, PALETTE(0)),
        SPRITE_PLAIN_CELL(32, SPRITE_TRANS, 1, 0, PAGE, PALETTE(0)),
        SPRITE_PLAIN_CELL(32, SPRITE_TRANS, 2, 0, PAGE, PALETTE(0)),
        SPRITE_PLAIN_CELL(32, SPRITE_TRANS, 3, 0, PAGE, PALETTE(0)),
        SPRITE_PLAIN_CELL(32, SPRITE_TRANS, 4, 0, PAGE, PALETTE(0)),
        SPRITE_PLAIN_CELL(32, SPRITE_TRANS, 5, 0, PAGE, PALETTE(0)),
        SPRITE_PLAIN_CELL(32, SPRITE_TRANS, 6, 0, PAGE, PALETTE(0)),
        SPRITE_PLAIN_CELL(32, SPRITE_TRANS, 7, 0, PAGE, PALETTE(0)),
    },
};
