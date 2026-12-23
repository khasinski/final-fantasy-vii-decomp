//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect hakou.
#include "../magic/effect_data.h"
#include "../magic/hakou.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

SPRITE_ANIM(3) g_HakouSparkAnim = {
    SPRITE_ANIM_MARK, 3, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -8, 112, 0, PAGE, PALETTE(1), 24, 24, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -8, 112, 16, PAGE, PALETTE(1), 16, 16, 16, 15),
        SPRITE_FRAME(SPRITE_TRANS, -16, -8, 128, 16, PAGE, PALETTE(1), 32, 31, 16, 15),
    },
};

// g_MagicSmokeFrames is its number of frames.
struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(3) frame0;
    SPRITE_FRAME_OF(2) frame1;
    SPRITE_FRAME_OF(1) frame2;
    SPRITE_FRAME_OF(2) frame3to4[2];
} g_HakouWakeAnim = {
    SPRITE_ANIM_MARK, 5,
    {0, 3, {
        SPRITE_QUAD(SPRITE_TRANS, -8, -80, 8, 0, PAGE, PALETTE(0), 16, 16, 88, 87),
        SPRITE_QUAD(SPRITE_TRANS, -16, -64, 0, 16, PAGE, PALETTE(0), 8, 8, 72, 71),
        SPRITE_QUAD(SPRITE_TRANS, 8, -56, 24, 24, PAGE, PALETTE(0), 8, 8, 64, 63),
    }},
    {0, 2, {
        SPRITE_QUAD(SPRITE_TRANS, -8, -80, 40, 0, PAGE, PALETTE(0), 16, 16, 88, 87),
        SPRITE_QUAD(SPRITE_TRANS, -16, -24, 32, 56, PAGE, PALETTE(0), 8, 8, 32, 31),
    }},
    SPRITE_FRAME(SPRITE_TRANS, -8, -80, 64, 0, PAGE, PALETTE(0), 16, 16, 88, 87),
    {
        {0, 2, {
            SPRITE_QUAD(SPRITE_TRANS, -8, -80, 80, 0, PAGE, PALETTE(0), 8, 8, 88, 87),
            SPRITE_QUAD(SPRITE_TRANS, 0, -72, 88, 8, PAGE, PALETTE(0), 8, 8, 80, 79),
        }},
        {0, 2, {
            SPRITE_QUAD(SPRITE_TRANS, -8, -72, 96, 8, PAGE, PALETTE(0), 8, 8, 80, 79),
            SPRITE_QUAD(SPRITE_TRANS, 0, -64, 104, 16, PAGE, PALETTE(0), 8, 7, 72, 71),
        }},
    },
};

SPRITE_ANIM(4) g_HakouBurstAnim = {
    SPRITE_ANIM_MARK, 4, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 112, 56, PAGE, PALETTE(2), 64, 63, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -12, -12, 112, 32, PAGE, PALETTE(2), 24, 24, 24, 24),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 136, 32, PAGE, PALETTE(2), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 152, 32, PAGE, PALETTE(2), 16, 16, 16, 16),
    },
};

s32 g_MagicLastTarget = 0;
MagicWaveEffect* g_MagicPageTask = 0;
s32 g_MagicDone = 0;
