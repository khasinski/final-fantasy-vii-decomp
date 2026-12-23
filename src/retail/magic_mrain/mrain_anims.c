//! PSYQ=3.3 CC1=2.6.3
// Data of the effect mrain between its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 960, 0)
#define PALETTE(row) getClut(128, 484 + (row))

// g_MagicBurstFrameCount is its number of frames.
SPRITE_ANIM(8) g_MrainBurstAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE, PALETTE(0)),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 64, PAGE, PALETTE(0), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 64, PAGE, PALETTE(0), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 64, PAGE, PALETTE(0), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 64, PAGE, PALETTE(0), 64, 63, 64, 63),
    },
};
