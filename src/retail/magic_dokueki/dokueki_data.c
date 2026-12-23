//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect dokueki, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has dokueki_data_jp.c
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

// g_MagicPuffAnimation of the code
static SPRITE_ANIM(16) s_PuffAnim = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 768, 0), getClut(128, 480)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 768, 0), getClut(128, 480)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 768, 0), getClut(128, 480)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE(1, 768, 0), getClut(128, 480)),
    },
};

static SPRITE_ANIM(16) s_CloudAnim0 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 832, 0), getClut(128, 481)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 832, 0), getClut(128, 481)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 832, 0), getClut(128, 481)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE(1, 832, 0), getClut(128, 481)),
    },
};

static SPRITE_ANIM(8) s_CloudAnim1 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 31, 32, 31),
    },
};

SpriteRenderDesc g_MagicCloud = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicCloudAnimations[] = {(SpriteAnim*)&s_CloudAnim0, (SpriteAnim*)&s_CloudAnim1};
SpriteRenderDesc g_MagicPuff = {(SpriteAnim*)&s_PuffAnim, {96, 96, 96, SPRITE_POLY}};
#endif
