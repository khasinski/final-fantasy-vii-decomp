//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect harrier, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

static SPRITE_ANIM(16) s_BurstAnim0 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 768, 0), getClut(128, 480)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 768, 0), getClut(128, 480)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 768, 0), getClut(128, 480)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE(1, 768, 0), getClut(128, 480)),
    },
};

static SPRITE_ANIM(8) s_BurstAnim1 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 832, 0), getClut(128, 481)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 832, 0), getClut(128, 481)),
    },
};

static SPRITE_ANIM(8) s_BurstAnim2 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 31, 32, 31),
    },
};

// g_MagicMuzzleFrameCount is its number of frames.
static SPRITE_ANIM(4) s_MuzzleAnim = {
    SPRITE_ANIM_MARK, 4, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 896, 0), getClut(128, 482)),
    },
};

SpriteRenderDesc g_MagicMuzzle = {(SpriteAnim*)&s_MuzzleAnim, {128, 128, 128, SPRITE_POLY}};
SVECTOR g_MagicMuzzleRotation = {0, -0x400, 0};
VECTOR g_MagicMuzzleScale = {0x1800, 0x1800, 0x1800};
SpriteRenderDesc g_MagicBurst = {(SpriteAnim*)&s_BurstAnim0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicBurstFrames[3] = {
    (SpriteAnim*)&s_BurstAnim0,
    (SpriteAnim*)&s_BurstAnim1,
    (SpriteAnim*)&s_BurstAnim2,
};
s16 g_MagicBurstScales[3] = {0x3000, 0x2000, 0x1000};
VECTOR g_MagicShotScale = {0x400, 0x400, 0x400};
ModelRenderDesc g_MagicShot = {0, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
SVECTOR g_MagicShotRotation = {-0x400, 0, 0};
