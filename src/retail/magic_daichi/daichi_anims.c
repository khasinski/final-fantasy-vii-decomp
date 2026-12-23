//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect daichi.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

// g_MagicSparkles of the code
SPRITE_ANIM(10) g_DaichiSparklesAnim = {
    SPRITE_ANIM_MARK, 10, {
        SPRITE_FRAME(0, -8, -8, 24, 24, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(0, -16, -16, 80, 16, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(0, -24, -24, 8, 72, PAGE, PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(0, -24, -24, 72, 72, PAGE, PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(0, -24, -24, 136, 8, PAGE, PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(0, -16, -16, 208, 16, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(0, -24, -24, 136, 72, PAGE, PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(0, -24, -16, 200, 80, PAGE, PALETTE(0), 48, 48, 32, 32),
        SPRITE_FRAME(0, -16, -8, 0, 0, PAGE, PALETTE(0), 32, 32, 16, 16),
        SPRITE_FRAME(0, -16, -8, 32, 0, PAGE, PALETTE(0), 32, 32, 16, 16),
    },
};

s32 g_MagicRibbonCount = 0;
