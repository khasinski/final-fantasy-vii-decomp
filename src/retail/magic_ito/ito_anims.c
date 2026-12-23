//! PSYQ=3.3 CC1=2.6.3
// Data of the effect ito between its pictures and models.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

SPRITE_ANIM(7) g_ItoWebAnim0 = {
    SPRITE_ANIM_MARK, 7, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 832, 0), getClut(128, 481)),
        SPRITE_CELL(64, SPRITE_TRANS, 0, 1, PAGE(1, 832, 0), getClut(128, 481)),
        SPRITE_CELL(64, SPRITE_TRANS, 1, 1, PAGE(1, 832, 0), getClut(128, 481)),
        SPRITE_CELL(64, SPRITE_TRANS, 2, 1, PAGE(1, 832, 0), getClut(128, 481)),
    },
};

SPRITE_ANIM(7) g_ItoWebAnim1 = {
    SPRITE_ANIM_MARK, 7, {
        SPRITE_ROW_64(SPRITE_FLIP_U | SPRITE_TRANS, 0, PAGE(1, 832, 0), getClut(128, 481)),
        SPRITE_CELL(64, SPRITE_FLIP_U | SPRITE_TRANS, 0, 1, PAGE(1, 832, 0), getClut(128, 481)),
        SPRITE_CELL(64, SPRITE_FLIP_U | SPRITE_TRANS, 1, 1, PAGE(1, 832, 0), getClut(128, 481)),
        SPRITE_CELL(64, SPRITE_FLIP_U | SPRITE_TRANS, 2, 1, PAGE(1, 832, 0), getClut(128, 481)),
    },
};

SPRITE_ANIM(8) g_ItoWebAnim2 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 31, 32, 31),
    },
};
