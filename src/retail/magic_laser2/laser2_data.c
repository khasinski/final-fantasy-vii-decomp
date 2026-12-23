//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect laser2, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

SPRITE_ANIM(4) g_MagicMuzzleFrames = {
    SPRITE_ANIM_MARK, 4, {
        SPRITE_PLAIN_ROW_64(SPRITE_TRANS, 0, PAGE(1, 768, 0), getClut(128, 480)),
    },
};

// g_MagicImpactFrameCount is its number of frames.
static SPRITE_ANIM(8) s_ImpactAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 160, PAGE(1, 768, 256), getClut(112, 499), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 160, PAGE(1, 768, 256), getClut(112, 499), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 160, PAGE(1, 768, 256), getClut(112, 499), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 160, PAGE(1, 768, 256), getClut(112, 499), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 160, PAGE(1, 768, 256), getClut(112, 499), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 160, PAGE(1, 768, 256), getClut(112, 499), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 160, PAGE(1, 768, 256), getClut(112, 499), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 160, PAGE(1, 768, 256), getClut(112, 499), 32, 31, 32, 31),
    },
};

s16 g_MagicLaserDir = 1;
SpriteRenderDesc g_MagicMuzzle = {(SpriteAnim*)&g_MagicMuzzleFrames, {96, 96, 96, SPRITE_POLY}};
SpriteRenderDesc g_MagicImpact = {(SpriteAnim*)&s_ImpactAnim, {128, 128, 128, SPRITE_POLY}};
