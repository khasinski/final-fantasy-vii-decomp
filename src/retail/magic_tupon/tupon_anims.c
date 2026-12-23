//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect tupon.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 480 + (row))

SPRITE_ANIM(1) g_TuponRockAnim0 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 0, 128, PAGE(1, 768, 0), PALETTE(0), 64, 63, 64, 61),
    },
};

SPRITE_ANIM(1) g_TuponRockAnim9 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 64, 192, PAGE(1, 768, 0), PALETTE(9), 64, 63, 64, 60),
    },
};

SPRITE_ANIM(1) g_TuponRockAnim10 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 128, 192, PAGE(1, 768, 0), PALETTE(10), 64, 63, 64, 60),
    },
};

SPRITE_ANIM(1) g_TuponRockAnim11 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 192, 192, PAGE(1, 768, 0), PALETTE(11), 64, 63, 64, 60),
    },
};

SPRITE_ANIM(1) g_TuponRockAnim12 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 0, 192, PAGE(1, 832, 0), PALETTE(12), 64, 63, 64, 60),
    },
};

SPRITE_ANIM(1) g_TuponRockAnim13 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 64, 192, PAGE(1, 832, 0), PALETTE(13), 64, 63, 64, 60),
    },
};

SPRITE_ANIM(1) g_TuponRockAnim14 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 128, 192, PAGE(1, 832, 0), PALETTE(14), 64, 63, 64, 60),
    },
};

SPRITE_ANIM(1) g_TuponRockAnim15 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 192, 192, PAGE(1, 832, 0), PALETTE(15), 64, 63, 64, 60),
    },
};

SPRITE_ANIM(1) g_TuponRockAnim1 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 64, 128, PAGE(1, 768, 0), PALETTE(1), 64, 63, 64, 61),
    },
};

SPRITE_ANIM(1) g_TuponRockAnim2 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 128, 128, PAGE(1, 768, 0), PALETTE(2), 64, 63, 64, 61),
    },
};

SPRITE_ANIM(1) g_TuponRockAnim3 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 192, 128, PAGE(1, 768, 0), PALETTE(3), 64, 63, 64, 61),
    },
};

SPRITE_ANIM(1) g_TuponRockAnim4 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 0, 128, PAGE(1, 832, 0), PALETTE(4), 64, 63, 64, 61),
    },
};

SPRITE_ANIM(1) g_TuponRockAnim5 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 64, 128, PAGE(1, 832, 0), PALETTE(5), 64, 63, 64, 61),
    },
};

SPRITE_ANIM(1) g_TuponRockAnim6 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 128, 128, PAGE(1, 832, 0), PALETTE(6), 64, 63, 64, 61),
    },
};

SPRITE_ANIM(1) g_TuponRockAnim7 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 192, 128, PAGE(1, 832, 0), PALETTE(7), 64, 63, 64, 61),
    },
};

SPRITE_ANIM(1) g_TuponRockAnim8 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 0, 192, PAGE(1, 768, 0), PALETTE(8), 64, 63, 64, 60),
    },
};

// g_MagicSmokeAnim of the code
SPRITE_ANIM(8) g_TuponSmokeAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(0, -32, -32, 0, 128, PAGE(1, 896, 0), PALETTE(16), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 64, 128, PAGE(1, 896, 0), PALETTE(16), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 128, 128, PAGE(1, 896, 0), PALETTE(16), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 192, 128, PAGE(1, 896, 0), PALETTE(16), 64, 63, 64, 64),
        SPRITE_FRAME(0, -32, -32, 0, 192, PAGE(1, 896, 0), PALETTE(16), 64, 64, 64, 60),
        SPRITE_FRAME(0, -32, -32, 64, 192, PAGE(1, 896, 0), PALETTE(16), 64, 64, 64, 60),
        SPRITE_FRAME(0, -32, -32, 128, 192, PAGE(1, 896, 0), PALETTE(16), 64, 64, 64, 60),
        SPRITE_FRAME(0, -32, -32, 192, 192, PAGE(1, 896, 0), PALETTE(16), 64, 63, 64, 60),
    },
};
