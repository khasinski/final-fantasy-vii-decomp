//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect freeze.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 896, 0)
#define PALETTE(row) getClut(128, 483 + (row))

// g_MagicPuffFrames of the code
SPRITE_ANIM(12) g_FreezePuffAnim = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE, PALETTE(0)),
    },
};
