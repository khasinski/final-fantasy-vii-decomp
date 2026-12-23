//! PSYQ=3.3 CC1=2.6.3
// Animations and descriptors of the effect threat.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

// g_MagicSpriteFrames is its number of frames.
static SPRITE_ANIM(10) s_SpriteAnim = {
    SPRITE_ANIM_MARK, 10, {
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -32, -32, 0, 0, PAGE, PALETTE(0), 64, 64),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -32, -32, 64, 0, PAGE, PALETTE(0), 64, 64),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -32, -32, 128, 0, PAGE, PALETTE(0), 64, 64),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -32, -32, 192, 0, PAGE, PALETTE(0), 63, 64),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -32, -32, 0, 64, PAGE, PALETTE(0), 64, 64),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -32, -32, 64, 64, PAGE, PALETTE(0), 64, 64),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -32, -32, 128, 64, PAGE, PALETTE(0), 64, 64),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -32, -32, 192, 64, PAGE, PALETTE(0), 63, 64),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -32, -32, 0, 128, PAGE, PALETTE(0), 64, 64),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -32, -32, 64, 128, PAGE, PALETTE(0), 64, 64),
    },
};

SpriteRenderDesc g_MagicSprite = {(SpriteAnim*)&s_SpriteAnim, {128, 128, 128, SPRITE_POLY}};
