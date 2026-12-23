//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect thundg1.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 960, 0)
#define PALETTE(row) getClut(128, 481 + (row))

// g_MagicBoltSparkFrames is its number of frames.
SPRITE_ANIM(7) g_Thundg1BoltSparkAnim = {
    SPRITE_ANIM_MARK, 7, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 0, PAGE, PALETTE(0), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 0, PAGE, PALETTE(0), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 0, PAGE, PALETTE(0), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 0, PAGE, PALETTE(0), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 64, PAGE, PALETTE(0), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 64, PAGE, PALETTE(0), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 64, PAGE, PALETTE(0), 64, 64, 64, 64),
    },
};
