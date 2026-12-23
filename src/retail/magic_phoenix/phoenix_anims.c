//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect phoenix.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 960, 0)
#define PALETTE(row) getClut(128, 483 + (row))

SPRITE_ANIM(1) g_PhoenixFlameAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -24, -24, 0, 0, PAGE, PALETTE(0), 64, 63, 64, 63),
    },
};

// g_MagicSparkleFrames of the code
SPRITE_ANIM(8) g_PhoenixSparkleAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(0, -16, -16, 0, 64, PAGE, PALETTE(1), 32, 32, 32, 31),
        SPRITE_FRAME(0, -16, -16, 32, 64, PAGE, PALETTE(1), 32, 32, 32, 31),
        SPRITE_FRAME(0, -16, -16, 64, 64, PAGE, PALETTE(1), 32, 32, 32, 31),
        SPRITE_FRAME(0, -16, -16, 96, 64, PAGE, PALETTE(1), 32, 32, 32, 31),
        SPRITE_FRAME(0, -16, -16, 128, 64, PAGE, PALETTE(1), 32, 32, 32, 31),
        SPRITE_FRAME(0, -16, -16, 160, 64, PAGE, PALETTE(1), 32, 32, 32, 31),
        SPRITE_FRAME(0, -16, -16, 192, 64, PAGE, PALETTE(1), 32, 32, 32, 31),
        SPRITE_FRAME(0, -16, -16, 224, 64, PAGE, PALETTE(1), 32, 31, 32, 31),
    },
};

SPRITE_ANIM(1) g_PhoenixWaveAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -16, -16, 64, 0, PAGE, PALETTE(2), 32, 31, 32, 31),
    },
};
