//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect tan.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 481 + (row))

// g_MagicImpactExactFrameCount is its number of frames.
SPRITE_ANIM(8) g_TanImpactExactAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 0, 0, PAGE, PALETTE(0), 32, 32),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 32, 0, PAGE, PALETTE(0), 32, 32),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 64, 0, PAGE, PALETTE(0), 32, 32),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 96, 0, PAGE, PALETTE(0), 32, 32),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 128, 0, PAGE, PALETTE(0), 32, 32),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 160, 0, PAGE, PALETTE(0), 32, 32),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 192, 0, PAGE, PALETTE(0), 32, 32),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 224, 0, PAGE, PALETTE(0), 31, 32),
    },
};
