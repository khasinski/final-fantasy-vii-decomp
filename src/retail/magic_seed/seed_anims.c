//! PSYQ=3.3 CC1=2.6.3
// Animations and descriptors of the effect seed.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 483 + (row))

// g_MagicPuffFrameCount is its number of frames.
static SPRITE_ANIM(8) s_PuffAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 0, 160, PAGE, PALETTE(0), 32, 32),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 32, 160, PAGE, PALETTE(0), 32, 32),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 64, 160, PAGE, PALETTE(0), 32, 32),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 96, 160, PAGE, PALETTE(0), 32, 32),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 128, 160, PAGE, PALETTE(0), 32, 32),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 160, 160, PAGE, PALETTE(0), 32, 32),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 192, 160, PAGE, PALETTE(0), 32, 32),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 224, 160, PAGE, PALETTE(0), 31, 32),
    },
};

SpriteRenderDesc g_MagicPuff = {(SpriteAnim*)&s_PuffAnim, {128, 128, 128, SPRITE_POLY}};
