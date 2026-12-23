//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect gospel.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 896, 0)
#define PALETTE(row) getClut(128, 480 + (row))

// g_MagicBurstFrames of the code
SPRITE_ANIM(8) g_GospelBurstAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(0, -8, -8, 0, 48, PAGE, PALETTE(0), 16, 16, 16, 15),
        SPRITE_FRAME(0, -24, -24, 0, 0, PAGE, PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(0, -32, -32, 48, 0, PAGE, PALETTE(0), 64, 64, 64, 63),
        SPRITE_FRAME(0, -32, -32, 112, 0, PAGE, PALETTE(0), 64, 64, 64, 63),
        SPRITE_CELL(32, 0, 6, 0, PAGE, PALETTE(0)),
        SPRITE_CELL(32, 0, 7, 0, PAGE, PALETTE(0)),
        SPRITE_FRAME(0, -16, -16, 192, 32, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(0, -16, -16, 224, 32, PAGE, PALETTE(0), 32, 31, 32, 31),
    },
};

// g_MagicSplashFrames of the code
SPRITE_ANIM(6) g_GospelSplashAnim = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_FRAME(0, -16, -16, 0, 64, PAGE, PALETTE(1), 32, 32, 32, 31),
        SPRITE_FRAME(0, -16, -16, 32, 64, PAGE, PALETTE(1), 32, 32, 32, 31),
        SPRITE_FRAME(0, -16, -16, 64, 64, PAGE, PALETTE(1), 32, 32, 32, 31),
        SPRITE_FRAME(0, -16, -16, 96, 64, PAGE, PALETTE(1), 32, 32, 32, 31),
        SPRITE_FRAME(0, -16, -16, 128, 64, PAGE, PALETTE(1), 32, 32, 32, 31),
        SPRITE_FRAME(0, -16, -16, 160, 64, PAGE, PALETTE(1), 32, 32, 32, 31),
    },
};
