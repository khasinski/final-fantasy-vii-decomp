//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect kinzan, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has kinzan_data_jp.c
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

static SPRITE_ANIM(4) s_CoinAnim = {
    SPRITE_ANIM_MARK, 4, {
#ifdef RETAIL_JP
        SPRITE_FRAME(0, -16, -32, 0, 0, PAGE, PALETTE(0), 32, 32, 64, 64),
#else
        SPRITE_FRAME(0, -16, -32, 0, 0, PAGE, PALETTE(0), 32, 32, 64, 63),
#endif
        SPRITE_FRAME(0, -12, -24, 32, 0, PAGE, PALETTE(0), 24, 24, 48, 48),
#ifdef RETAIL_JP
        SPRITE_FRAME(0, -8, -16, 56, 0, PAGE, PALETTE(0), 16, 16, 32, 32),
        SPRITE_CELL(16, 0, 2, 3, PAGE, PALETTE(0)),
#else
        SPRITE_FRAME(0, -8, -16, 56, 0, PAGE, PALETTE(0), 16, 15, 32, 32),
        SPRITE_FRAME(0, -8, -8, 32, 48, PAGE, PALETTE(0), 16, 16, 16, 15),
#endif
    },
};

SpriteRenderDesc g_MagicCoin = {(SpriteAnim*)&s_CoinAnim, {128, 128, 128, SPRITE_POLY}};
s16 g_MagicFlashLevel = 0;
#endif
