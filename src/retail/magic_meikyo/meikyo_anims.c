//! PSYQ=3.3 CC1=2.6.3
// Data of the effect meikyo between its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

SPRITE_ANIM(1) g_MeikyoGlintAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 0, 0, PAGE, PALETTE(0), 48, 48, 48, 48),
    },
};
