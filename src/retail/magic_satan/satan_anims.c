//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect satan.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 960, 0)
#define PALETTE(row) getClut(128, 480 + (row))

SPRITE_ANIM(16) g_SatanTrailAnim = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE, PALETTE(0)),
    },
};
