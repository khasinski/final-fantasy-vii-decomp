//! PSYQ=3.3 CC1=2.6.3
// Data of the effect mod between its pictures and models.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

SPRITE_ANIM(4) g_ModRingAnim0 = {
    SPRITE_ANIM_MARK, 4, {
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -8, -240, 48, 0, PAGE(1, 960, 0), getClut(128, 483), 16, 16, 240,
            240),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -8, -240, 32, 0, PAGE(1, 960, 0), getClut(128, 483), 16, 16, 240,
            240),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -8, -240, 16, 0, PAGE(1, 960, 0), getClut(128, 483), 16, 16, 240,
            240),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -8, -240, 0, 0, PAGE(1, 960, 0), getClut(128, 483), 16, 16, 240,
            240),
    },
};

SPRITE_ANIM(4) g_ModRingAnim1 = {
    SPRITE_ANIM_MARK, 4, {
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -8, -240, 112, 0, PAGE(1, 960, 0), getClut(128, 484), 16, 16,
            240, 240),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -8, -240, 96, 0, PAGE(1, 960, 0), getClut(128, 484), 16, 16, 240,
            240),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -8, -240, 80, 0, PAGE(1, 960, 0), getClut(128, 484), 16, 16, 240,
            240),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -8, -240, 64, 0, PAGE(1, 960, 0), getClut(128, 484), 16, 16, 240,
            240),
    },
};

SPRITE_ANIM(8) g_ModPuffAnim0 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_32(SPRITE_TRANS, 0, PAGE(1, 640, 256), getClut(112, 480)),
    },
};

SPRITE_ANIM(8) g_ModPuffAnim1 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_32(SPRITE_TRANS | SPRITE_PALETTE(9), 0, PAGE(1, 640, 256), getClut(112, 489)),
    },
};

SPRITE_ANIM(8) g_ModPuffAnim2 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_32(SPRITE_TRANS | SPRITE_PALETTE(7), 3, PAGE(1, 640, 256), getClut(112, 487)),
    },
};
