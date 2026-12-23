//! PSYQ=3.3 CC1=2.6.3
// Data of the effect lunatic between its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 896, 0)
#define PALETTE(row) getClut(128, 481 + (row))

SPRITE_ANIM(16) g_LunaticSparkleAnim = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_CELL(64, SPRITE_TRANS, 3, 3, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE, PALETTE(0)),
        SPRITE_CELL(64, SPRITE_TRANS, 0, 3, PAGE, PALETTE(0)),
        SPRITE_CELL(64, SPRITE_TRANS, 1, 3, PAGE, PALETTE(0)),
        SPRITE_CELL(64, SPRITE_TRANS, 2, 3, PAGE, PALETTE(0)),
    },
};
