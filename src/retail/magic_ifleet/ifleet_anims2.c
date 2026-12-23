//! PSYQ=3.3 CC1=2.6.3
// Data of the effect ifleet between its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has ifleet_anims2_jp.c
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 960, 0)
#define PALETTE(row) getClut(128, 492 + (row))

SPRITE_ANIM(16) g_IfleetSmokeAnim = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(0, 0, PAGE, PALETTE(0)),
        SPRITE_ROW_64(0, 1, PAGE, PALETTE(0)),
        SPRITE_ROW_64(0, 2, PAGE, PALETTE(0)),
        SPRITE_ROW_64(0, 3, PAGE, PALETTE(0)),
    },
};
#endif
