//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect bushin2.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has bushin2_anims_jp.c
#include "../magic/effect_data.h"

// g_MagicImpactFrameCount is its number of frames.
SPRITE_ANIM(8) g_Bushin2ImpactAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_CELL(64, SPRITE_TRANS, 0, 0, TPAGE(0, 1, 768, 0), getClut(128, 480)),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 0, TPAGE(0, 1, 768, 0), getClut(128, 480), 64, 63, 64, 64),
        SPRITE_CELL(64, SPRITE_TRANS, 0, 1, TPAGE(0, 1, 768, 0), getClut(128, 480)),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 64, TPAGE(0, 1, 768, 0), getClut(128, 480), 64, 63, 64, 64),
        SPRITE_CELL(64, SPRITE_TRANS, 0, 2, TPAGE(0, 1, 768, 0), getClut(128, 480)),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 128, TPAGE(0, 1, 768, 0), getClut(128, 480), 64, 63, 64, 64),
        SPRITE_CELL(64, SPRITE_TRANS, 0, 3, TPAGE(0, 1, 768, 0), getClut(128, 480)),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 192, TPAGE(0, 1, 768, 0), getClut(128, 480), 64, 63, 64, 63),
    },
};

// g_MagicSparkMaxFrame is its number of frames.
SPRITE_ANIM(8) g_Bushin2SparkAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, TPAGE(0, 1, 832, 0), getClut(128, 484)),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 64, TPAGE(0, 1, 832, 0), getClut(128, 484), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 64, TPAGE(0, 1, 832, 0), getClut(128, 484), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 64, TPAGE(0, 1, 832, 0), getClut(128, 484), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 64, TPAGE(0, 1, 832, 0), getClut(128, 484), 64, 63, 64, 63),
    },
};

SPRITE_ANIM_OF(1, 16) g_Bushin2TunnelAnim = {
    SPRITE_ANIM_MARK, 1, {
        {0, 16, {
            SPRITE_QUAD(SPRITE_TRANS, -64, -64, 0, 0, TPAGE(1, 1, 896, 0), getClut(768, 255), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, -64, 32, 0, TPAGE(1, 1, 896, 0), getClut(768, 255), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -64, 64, 0, TPAGE(1, 1, 896, 0), getClut(768, 255), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 32, -64, 96, 0, TPAGE(1, 1, 896, 0), getClut(768, 255), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -64, -32, 0, 32, TPAGE(1, 1, 896, 0), getClut(768, 255), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 32, 32, TPAGE(1, 1, 896, 0), getClut(768, 255), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 64, 32, TPAGE(1, 1, 896, 0), getClut(768, 255), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 32, -32, 96, 32, TPAGE(1, 1, 896, 0), getClut(768, 255), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -64, 0, 0, 64, TPAGE(1, 1, 896, 0), getClut(768, 255), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 32, 64, TPAGE(1, 1, 896, 0), getClut(768, 255), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 64, 64, TPAGE(1, 1, 896, 0), getClut(768, 255), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 32, 0, 96, 64, TPAGE(1, 1, 896, 0), getClut(768, 255), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -64, 32, 0, 96, TPAGE(1, 1, 896, 0), getClut(768, 255), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, -32, 32, 32, 96, TPAGE(1, 1, 896, 0), getClut(768, 255), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 32, 64, 96, TPAGE(1, 1, 896, 0), getClut(768, 255), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 32, 32, 96, 96, TPAGE(1, 1, 896, 0), getClut(768, 255), 32, 31, 32, 31),
        }},
    },
};
#endif
