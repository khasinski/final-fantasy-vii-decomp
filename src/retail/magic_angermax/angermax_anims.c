//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect angermax.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

// g_MagicFlashFrames of the code
SPRITE_ANIM(8) g_AngermaxFlashAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_CELL(64, 0, 0, 0, PAGE, PALETTE(0)),
        SPRITE_FRAME(0, -32, -32, 64, 0, PAGE, PALETTE(0), 64, 63, 64, 64),
        SPRITE_CELL(64, 0, 0, 2, PAGE, PALETTE(0)),
        SPRITE_FRAME(0, -32, -32, 64, 128, PAGE, PALETTE(0), 64, 63, 64, 64),
        SPRITE_CELL(64, 0, 0, 1, PAGE, PALETTE(0)),
        SPRITE_FRAME(0, -32, -32, 64, 64, PAGE, PALETTE(0), 64, 63, 64, 64),
        SPRITE_CELL(64, 0, 0, 3, PAGE, PALETTE(0)),
        SPRITE_FRAME(0, -32, -32, 64, 192, PAGE, PALETTE(0), 64, 63, 64, 63),
    },
};
