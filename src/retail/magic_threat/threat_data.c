//! PSYQ=3.3 CC1=2.6.3
// Animations and descriptors of the effect threat.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

// g_MagicSpriteFrames is its number of frames.
static SPRITE_ANIM(10) s_SpriteAnim = {
    SPRITE_ANIM_MARK, 10, {
        SPRITE_PLAIN_ROW_64(SPRITE_TRANS, 0, PAGE, PALETTE(0)),
        SPRITE_PLAIN_ROW_64(SPRITE_TRANS, 1, PAGE, PALETTE(0)),
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 0, 2, PAGE, PALETTE(0)),
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 1, 2, PAGE, PALETTE(0)),
    },
};

SpriteRenderDesc g_MagicSprite = {(SpriteAnim*)&s_SpriteAnim, {128, 128, 128, SPRITE_POLY}};
