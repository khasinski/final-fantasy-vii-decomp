//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect garyu.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has garyu_anims_jp.c
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 832, 0)
#define PALETTE(row) getClut(128, 480 + (row))

SPRITE_ANIM(16) g_GaryuSmokeAnim = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 192, PAGE, PALETTE(0), 64, 63, 64, 62),
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE, PALETTE(0)),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 192, PAGE, PALETTE(0), 64, 64, 64, 62),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 192, PAGE, PALETTE(0), 64, 64, 64, 62),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 192, PAGE, PALETTE(0), 64, 64, 64, 62),
    },
};
#endif
