//! PSYQ=3.3 CC1=2.6.3
// Data of the effect mgbeam between its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 482 + (row))

// g_MagicPuffFrameCount is its number of frames.
SPRITE_ANIM(8) g_MgbeamPuffAnim = {
    SPRITE_ANIM_MARK, 8, {
#ifdef RETAIL_JP
        SPRITE_ROW_32(SPRITE_TRANS, 4, PAGE, PALETTE(0)),
#else
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 128, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 128, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 128, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 128, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 128, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 128, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 128, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 128, PAGE, PALETTE(0), 32, 31, 32, 31),
#endif
    },
};
