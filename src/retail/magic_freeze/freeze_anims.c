//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect freeze.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 896, 0)
#define PALETTE(row) getClut(128, 482 + (row))

SPRITE_ANIM(1) g_FreezeFlakeAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 0, 0, PAGE, PALETTE(0), 48, 48, 48, 47),
    },
};
