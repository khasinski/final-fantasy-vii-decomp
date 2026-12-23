//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect titan.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

// g_MagicSparkFrames of the code
SPRITE_ANIM(8) g_TitanSparkAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 160, PAGE(1, 640, 256), getClut(112, 488), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 160, PAGE(1, 640, 256), getClut(112, 488), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 160, PAGE(1, 640, 256), getClut(112, 488), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 160, PAGE(1, 640, 256), getClut(112, 488), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 160, PAGE(1, 640, 256), getClut(112, 488), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 160, PAGE(1, 640, 256), getClut(112, 488), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 160, PAGE(1, 640, 256), getClut(112, 488), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 160, PAGE(1, 640, 256), getClut(112, 488), 32, 31, 32, 32),
    },
};

// g_MagicDustFrames of the code
SPRITE_ANIM(16) g_TitanDustAnim = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_FRAME(SPRITE_TRANS, -22, -58, 0, 64, PAGE(1, 960, 0), getClut(128, 480), 32, 32, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -22, -92, 0, 160, PAGE(1, 960, 0), getClut(128, 480), 32, 32, 96, 95),
        SPRITE_FRAME(SPRITE_TRANS, -22, -94, 32, 32, PAGE(1, 960, 0), getClut(128, 480), 32, 32, 96, 96),
        SPRITE_FRAME(SPRITE_TRANS, -22, -96, 32, 160, PAGE(1, 960, 0), getClut(128, 480), 32, 32, 96, 95),
        SPRITE_FRAME(SPRITE_TRANS, -22, -130, 64, 0, PAGE(1, 960, 0), getClut(128, 480), 32, 32, 128, 128),
        SPRITE_FRAME(SPRITE_TRANS, -22, -132, 64, 128, PAGE(1, 960, 0), getClut(128, 480), 32, 32, 128, 127),
        SPRITE_FRAME(SPRITE_TRANS, -22, -134, 96, 0, PAGE(1, 960, 0), getClut(128, 480), 32, 32, 128, 128),
        SPRITE_FRAME(SPRITE_TRANS, -22, -136, 96, 128, PAGE(1, 960, 0), getClut(128, 480), 32, 32, 128, 127),
        SPRITE_FRAME(SPRITE_TRANS, -22, -138, 128, 0, PAGE(1, 960, 0), getClut(128, 480), 32, 32, 128, 128),
        SPRITE_FRAME(SPRITE_TRANS, -22, -140, 128, 128, PAGE(1, 960, 0), getClut(128, 480), 32, 32, 128, 127),
        SPRITE_FRAME(SPRITE_TRANS, -22, -142, 160, 0, PAGE(1, 960, 0), getClut(128, 480), 32, 32, 128, 128),
        SPRITE_FRAME(SPRITE_TRANS, -22, -144, 160, 128, PAGE(1, 960, 0), getClut(128, 480), 32, 32, 128, 127),
        SPRITE_FRAME(SPRITE_TRANS, -22, -146, 192, 0, PAGE(1, 960, 0), getClut(128, 480), 32, 32, 128, 128),
        SPRITE_FRAME(SPRITE_TRANS, -22, -148, 192, 128, PAGE(1, 960, 0), getClut(128, 480), 32, 32, 96, 96),
        SPRITE_FRAME(SPRITE_TRANS, -22, -150, 224, 0, PAGE(1, 960, 0), getClut(128, 480), 32, 31, 96, 96),
        SPRITE_FRAME(SPRITE_TRANS, -22, -152, 224, 128, PAGE(1, 960, 0), getClut(128, 480), 32, 31, 96, 96),
    },
};
