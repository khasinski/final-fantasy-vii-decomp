//! PSYQ=3.3 CC1=2.6.3
// Data of the effect hikari between its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

// g_MagicImpactExactFrameCount is its number of frames.
SPRITE_ANIM(6) g_HikariImpactExactAnim = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_PLAIN_ROW_64(SPRITE_TRANS, 0, PAGE, PALETTE(0)),
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 0, 1, PAGE, PALETTE(0)),
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 1, 1, PAGE, PALETTE(0)),
    },
};
