//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect brand.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

SPRITE_ANIM_OF(2, 2) g_BrandSlashAnim = {
    SPRITE_ANIM_MARK, 2, {
        {0, 2, {
            SPRITE_QUAD(0, -24, -256, 0, 0, PAGE, PALETTE(0), 48, 48, 128, 127),
            SPRITE_QUAD(0, -24, -128, 128, 0, PAGE, PALETTE(0), 48, 47, 128, 127),
        }},
        {0, 2, {
            SPRITE_QUAD(SPRITE_FLIP_U, -24, -256, 0, 0, PAGE, PALETTE(0), 48, 48, 128, 127),
            SPRITE_QUAD(SPRITE_FLIP_U, -24, -128, 128, 0, PAGE, PALETTE(0), 48, 47, 128, 127),
        }},
    },
};

// g_MagicSmokeA of the code
// g_MagicSmokeFrameCount is its number of frames.
SPRITE_ANIM(8) g_BrandSmokeAAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(0, -16, -16, 48, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(0, -16, -16, 80, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(0, -16, -16, 48, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(0, -16, -16, 80, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(0, -16, -16, 48, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(0, -16, -16, 80, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(0, -16, -16, 48, 96, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(0, -16, -16, 80, 96, PAGE, PALETTE(0), 32, 32, 32, 31),
    },
};

// g_MagicSmokeB of the code
static SPRITE_ANIM(8) s_SmokeBAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_FLIP_U, -16, -16, 48, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U, -16, -16, 80, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U, -16, -16, 48, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U, -16, -16, 80, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U, -16, -16, 48, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U, -16, -16, 80, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U, -16, -16, 48, 96, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_FLIP_U, -16, -16, 80, 96, PAGE, PALETTE(0), 32, 32, 32, 31),
    },
};
