//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect hari1000, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has hari1000_data_jp.c
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 481 + (row))

// g_MagicStarFrameCount is its number of frames.
static SPRITE_ANIM(20) s_StarAnim = {
    SPRITE_ANIM_MARK, 20, {
        SPRITE_CELL(32, SPRITE_TRANS, 0, 4, PAGE, PALETTE(0)),
        SPRITE_CELL(32, SPRITE_TRANS, 1, 4, PAGE, PALETTE(0)),
        SPRITE_CELL(32, SPRITE_TRANS, 2, 4, PAGE, PALETTE(0)),
        SPRITE_CELL(32, SPRITE_TRANS, 3, 4, PAGE, PALETTE(0)),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 160, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 16, 160, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 160, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 48, 160, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 160, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 80, 160, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 160, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 112, 160, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 176, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 16, 176, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 176, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 48, 176, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 176, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 80, 176, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 176, PAGE, PALETTE(0), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 112, 176, PAGE, PALETTE(0), 16, 16, 16, 16),
    },
};

// g_MagicPuffFrameCount is its number of frames.
static SPRITE_ANIM(8) s_PuffAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_32(SPRITE_TRANS, 6, PAGE, PALETTE(1)),
    },
};

SpriteRenderDesc g_MagicPuff = {(SpriteAnim*)&s_PuffAnim, {128, 128, 128, SPRITE_POLY}};
SVECTOR g_MagicTurn = {0, 0, 0};
SpriteRenderDesc g_MagicStar = {(SpriteAnim*)&s_StarAnim, {128, 128, 128, SPRITE_POLY}};
// not used
s32 g_MagicUnusedLevel = 0;
VECTOR g_MagicNeedleScale = {0x600, 0x600, 0x600};
#endif
