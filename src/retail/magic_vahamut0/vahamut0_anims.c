//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect vahamut0.
#include "../magic/effect_data.h"
SPRITE_ANIM(1) g_Vahamut0LensFlareAnim0 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -64, -64, 0, 64, TPAGE(0, 1, 768, 256), getClut(128, 483), 128, 127, 128, 127),
    },
};

SPRITE_ANIM(1) g_Vahamut0LensFlareAnim1 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 192, 64, TPAGE(0, 1, 704, 256), getClut(128, 484), 64, 63, 64, 63),
    },
};

SPRITE_ANIM(1) g_Vahamut0LensFlareAnim2 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -40, -40, 128, 0, TPAGE(0, 1, 768, 256), getClut(128, 485), 80, 79, 80, 79),
    },
};

SPRITE_ANIM(1) g_Vahamut0LensFlareAnim3 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -16, -16, 208, 0, TPAGE(0, 1, 768, 256), getClut(128, 486), 32, 31, 32, 31),
    },
};

// g_MagicSmokeAnim of the code
SPRITE_ANIM(16) g_Vahamut0SmokeAnim = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_FRAME(0, -32, -32, 0, 0, TPAGE(1, 1, 768, 0), getClut(768, 255), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 64, 0, TPAGE(1, 1, 768, 0), getClut(768, 255), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 128, 0, TPAGE(1, 1, 768, 0), getClut(768, 255), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 192, 0, TPAGE(1, 1, 768, 0), getClut(768, 255), 64, 63, 64, 64),
        SPRITE_FRAME(0, -32, -32, 0, 64, TPAGE(1, 1, 768, 0), getClut(768, 255), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 64, 64, TPAGE(1, 1, 768, 0), getClut(768, 255), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 128, 64, TPAGE(1, 1, 768, 0), getClut(768, 255), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 192, 64, TPAGE(1, 1, 768, 0), getClut(768, 255), 64, 63, 64, 64),
        SPRITE_FRAME(0, -32, -32, 0, 128, TPAGE(1, 1, 768, 0), getClut(768, 255), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 64, 128, TPAGE(1, 1, 768, 0), getClut(768, 255), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 128, 128, TPAGE(1, 1, 768, 0), getClut(768, 255), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 192, 128, TPAGE(1, 1, 768, 0), getClut(768, 255), 64, 63, 64, 64),
        SPRITE_FRAME(0, -32, -32, 0, 192, TPAGE(1, 1, 768, 0), getClut(768, 255), 64, 64, 64, 61),
        SPRITE_FRAME(0, -32, -32, 64, 192, TPAGE(1, 1, 768, 0), getClut(768, 255), 64, 64, 64, 61),
        SPRITE_FRAME(0, -32, -32, 128, 192, TPAGE(1, 1, 768, 0), getClut(768, 255), 64, 64, 64, 61),
        SPRITE_FRAME(0, -32, -32, 192, 192, TPAGE(1, 1, 768, 0), getClut(768, 255), 64, 63, 64, 61),
    },
};
