//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect vahamut.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 896, 0)
#define PALETTE(row) getClut(128, 480 + (row))

SPRITE_ANIM(1) g_MagicFirstSparkFrames = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(SPRITE_TRANS, -64, -64, 0, 0, PAGE, PALETTE(0), 128, 127, 128, 127),
    },
};

SPRITE_ANIM(1) g_MagicSparkFrames = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(SPRITE_TRANS, -64, -64, 128, 0, PAGE, PALETTE(1), 128, 127, 128, 127),
    },
};
