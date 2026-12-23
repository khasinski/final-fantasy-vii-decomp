//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect tan.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 482 + (row))

SPRITE_ANIM(1) g_TanShotAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -32, -32, 64, 32, PAGE, PALETTE(0), 64, 64),
    },
};
