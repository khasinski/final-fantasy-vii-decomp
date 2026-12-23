//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect beat.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 480 + (row))

// g_MagicDustFrameCount is its number of frames.
SPRITE_ANIM(10) g_BeatDustAnim = {
    SPRITE_ANIM_MARK, 10, {
        SPRITE_FRAME(0, -8, -8, 24, 24, PAGE(1, 768, 0), PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(0, -16, -16, 80, 16, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(0, -24, -24, 8, 72, PAGE(1, 768, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(0, -24, -24, 72, 72, PAGE(1, 768, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(0, -24, -24, 136, 8, PAGE(1, 768, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(0, -16, -16, 208, 16, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(0, -24, -24, 136, 72, PAGE(1, 768, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(0, -24, -16, 200, 80, PAGE(1, 768, 0), PALETTE(0), 48, 48, 32, 32),
        SPRITE_FRAME(0, -16, -8, 0, 0, PAGE(1, 768, 0), PALETTE(0), 32, 32, 16, 16),
        SPRITE_FRAME(0, -16, -8, 32, 0, PAGE(1, 768, 0), PALETTE(0), 32, 32, 16, 16),
    },
};

SPRITE_ANIM(4) g_BeatSparkAnim = {
    SPRITE_ANIM_MARK, 4, {
        SPRITE_FRAME(0, -32, -32, 0, 32, PAGE(1, 832, 0), PALETTE(0), 64, 64, 64, 63),
        SPRITE_FRAME(0, -24, -24, 64, 0, PAGE(1, 832, 0), PALETTE(0), 48, 47, 48, 48),
        SPRITE_CELL(32, 0, 1, 0, PAGE(1, 832, 0), PALETTE(0)),
        SPRITE_FRAME(0, -8, -8, 8, 8, PAGE(1, 832, 0), PALETTE(0), 16, 16, 16, 16),
    },
};

// g_MagicSmokeA of the code
static SPRITE_ANIM(10) s_SmokeAAnim = {
    SPRITE_ANIM_MARK, 10, {
        SPRITE_CELL(32, 0, 0, 4, PAGE(1, 768, 0), PALETTE(2)),
        SPRITE_CELL(32, 0, 1, 4, PAGE(1, 768, 0), PALETTE(2)),
        SPRITE_CELL(32, 0, 2, 4, PAGE(1, 768, 0), PALETTE(2)),
        SPRITE_FRAME(0, -16, -16, 96, 128, PAGE(1, 768, 0), PALETTE(2), 32, 31, 32, 32),
        SPRITE_CELL(32, 0, 0, 5, PAGE(1, 768, 0), PALETTE(2)),
        SPRITE_CELL(32, 0, 1, 5, PAGE(1, 768, 0), PALETTE(2)),
        SPRITE_CELL(32, 0, 2, 5, PAGE(1, 768, 0), PALETTE(2)),
        SPRITE_FRAME(0, -16, -16, 96, 160, PAGE(1, 768, 0), PALETTE(2), 32, 31, 32, 32),
        SPRITE_FRAME(0, -16, -16, 0, 192, PAGE(1, 768, 0), PALETTE(2), 32, 32, 32, 31),
        SPRITE_FRAME(0, -16, -16, 32, 192, PAGE(1, 768, 0), PALETTE(2), 32, 32, 32, 31),
    },
};

// g_MagicSmokeB of the code
static SPRITE_ANIM(10) s_SmokeBAnim = {
    SPRITE_ANIM_MARK, 10, {
        SPRITE_CELL(32, 0, 4, 4, PAGE(1, 768, 0), PALETTE(3)),
        SPRITE_CELL(32, 0, 5, 4, PAGE(1, 768, 0), PALETTE(3)),
        SPRITE_CELL(32, 0, 6, 4, PAGE(1, 768, 0), PALETTE(3)),
        SPRITE_CELL(32, 0, 7, 4, PAGE(1, 768, 0), PALETTE(3)),
        SPRITE_CELL(32, 0, 4, 5, PAGE(1, 768, 0), PALETTE(3)),
        SPRITE_CELL(32, 0, 5, 5, PAGE(1, 768, 0), PALETTE(3)),
        SPRITE_CELL(32, 0, 6, 5, PAGE(1, 768, 0), PALETTE(3)),
        SPRITE_CELL(32, 0, 7, 5, PAGE(1, 768, 0), PALETTE(3)),
        SPRITE_FRAME(0, -16, -16, 128, 192, PAGE(1, 768, 0), PALETTE(3), 32, 32, 32, 31),
        SPRITE_FRAME(0, -16, -16, 160, 192, PAGE(1, 768, 0), PALETTE(3), 32, 32, 32, 31),
    },
};
