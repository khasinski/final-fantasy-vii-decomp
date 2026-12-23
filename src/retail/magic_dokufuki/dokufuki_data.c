//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect dokufuki, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has dokufuki_data_jp.c
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 480 + (row))

// g_MagicPuffAnimation of the code
static SPRITE_ANIM(16) s_PuffAnim = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(2, 768, 0), PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(2, 768, 0), PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(2, 768, 0), PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE(2, 768, 0), PALETTE(0)),
    },
};

static SPRITE_ANIM(16) s_CloudAnim0 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(2, 832, 0), PALETTE(1)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(2, 832, 0), PALETTE(1)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(2, 832, 0), PALETTE(1)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE(2, 832, 0), PALETTE(1)),
    },
};

static SPRITE_ANIM(8) s_CloudAnim1 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_32(SPRITE_TRANS, 0, PAGE(1, 896, 0), PALETTE(2)),
    },
};

s16 g_MagicMouthBone = 6;
SpriteRenderDesc g_MagicCloud = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicCloudAnimations[] = {(SpriteAnim*)&s_CloudAnim0, (SpriteAnim*)&s_CloudAnim1};
SpriteRenderDesc g_MagicPuff = {(SpriteAnim*)&s_PuffAnim, {32, 32, 32, SPRITE_POLY}};
#endif
