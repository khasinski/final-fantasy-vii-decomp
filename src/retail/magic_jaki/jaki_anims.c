//! PSYQ=3.3 CC1=2.6.3
// Data of the effect jaki between its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

SPRITE_ANIM(4) g_JakiStreakAnim = {
    SPRITE_ANIM_MARK, 4, {
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 0, 0, PAGE, PALETTE(0), 16, 16, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -8, -24, 16, 0, PAGE, PALETTE(0), 16, 16, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -8, -16, 32, 0, PAGE, PALETTE(0), 16, 16, 32, 32),
        SPRITE_CELL(16, SPRITE_TRANS, 3, 0, PAGE, PALETTE(0)),
    },
};

SPRITE_ANIM(3) g_JakiSparkAnim = {
    SPRITE_ANIM_MARK, 3, {
        SPRITE_FRAME(SPRITE_TRANS, -12, -12, 64, 0, PAGE, PALETTE(0), 24, 24, 24, 24),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 64, 24, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 64, 40, PAGE, PALETTE(0), 16, 16, 16, 16),
    },
};
