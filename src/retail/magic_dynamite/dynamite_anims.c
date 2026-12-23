//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect dynamite.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has dynamite_anims_jp.c
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

SPRITE_ANIM(3) g_DynamiteDebrisAnim = {
    SPRITE_ANIM_MARK, 3, {
        SPRITE_FRAME(0, -16, -24, 0, 0, PAGE, PALETTE(0), 32, 32, 48, 48),
        SPRITE_FRAME(0, -16, -24, 32, 0, PAGE, PALETTE(0), 32, 32, 48, 48),
        SPRITE_CELL(32, 0, 2, 0, PAGE, PALETTE(0)),
    },
};
#endif
