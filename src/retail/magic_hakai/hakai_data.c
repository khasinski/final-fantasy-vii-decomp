//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect hakai, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has hakai_data_jp.c
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

static SPRITE_ANIM(12) s_BurstAnim0 = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -24, 0, 0, PAGE, PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -32, -24, 64, 0, PAGE, PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -32, -24, 128, 0, PAGE, PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -32, -24, 192, 0, PAGE, PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -32, -24, 0, 64, PAGE, PALETTE(0), 64, 64, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -32, -24, 64, 64, PAGE, PALETTE(0), 64, 64, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -32, -24, 128, 64, PAGE, PALETTE(0), 64, 64, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -32, -24, 192, 64, PAGE, PALETTE(0), 64, 63, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -32, -24, 0, 128, PAGE, PALETTE(0), 64, 64, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -32, -24, 64, 128, PAGE, PALETTE(0), 64, 64, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -32, -24, 128, 128, PAGE, PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -32, -24, 192, 128, PAGE, PALETTE(0), 48, 48, 48, 48),
    },
};

static SPRITE_ANIM(12) s_BurstAnim1 = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_FLIP_V | SPRITE_TRANS, 0, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_FLIP_V | SPRITE_TRANS, 1, PAGE, PALETTE(0)),
#ifdef RETAIL_JP
        SPRITE_ROW_64(SPRITE_FLIP_V | SPRITE_TRANS, 2, PAGE, PALETTE(0)),
#else
        SPRITE_FRAME(SPRITE_FLIP_V | SPRITE_TRANS, -32, -32, 0, 128, PAGE, PALETTE(0), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_FLIP_V | SPRITE_TRANS, -32, -32, 64, 128, PAGE, PALETTE(0), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_FLIP_V | SPRITE_TRANS, -32, -32, 128, 128, PAGE, PALETTE(0), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_FLIP_V | SPRITE_TRANS, -32, -32, 192, 128, PAGE, PALETTE(0), 64, 63, 64, 63),
#endif
    },
};

SpriteRenderDesc g_MagicBurst = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicBurstFrames[2] = {(SpriteAnim*)&s_BurstAnim0, (SpriteAnim*)&s_BurstAnim1};
#endif
