//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect mizufuki, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has mizufuki_data_jp.c
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

extern s32 g_MizufukiFountainModel[];

// g_MagicImpactExactFrameCount is its number of frames.
static SPRITE_ANIM(8) s_ImpactExactAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 960, 0), getClut(128, 488)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE(1, 960, 0), getClut(128, 488)),
    },
};

static SPRITE_ANIM(12) s_JetAnim = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 768, 0), getClut(128, 480)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 768, 0), getClut(128, 480)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 768, 0), getClut(128, 480)),
    },
};

// g_MagicStreamFrames is its number of frames.
static struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(3) frame0;
    SPRITE_FRAME_OF(1) frame1to15[15];
} s_StreamAnim = {
    SPRITE_ANIM_MARK, 16,
    {0, 3, {
        SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, -32, 248, 224, PAGE(1, 832, 0), getClut(128, 481), 0, 0),
        SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, -32, 248, 224, PAGE(1, 832, 0), getClut(128, 481), 0, 0),
        SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 0, PAGE(1, 832, 0), getClut(128, 481), 64, 64, 64, 64),
    }},
    {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 0, PAGE(1, 832, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 0, PAGE(1, 832, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 0, PAGE(1, 832, 0), getClut(128, 481), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 64, PAGE(1, 832, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 64, PAGE(1, 832, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 64, PAGE(1, 832, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 64, PAGE(1, 832, 0), getClut(128, 481), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 128, PAGE(1, 832, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 128, PAGE(1, 832, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 128, PAGE(1, 832, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 128, PAGE(1, 832, 0), getClut(128, 481), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 192, PAGE(1, 832, 0), getClut(128, 481), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 192, PAGE(1, 832, 0), getClut(128, 481), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 192, PAGE(1, 832, 0), getClut(128, 481), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 192, PAGE(1, 832, 0), getClut(128, 481), 64, 63, 64, 63),
    },
};

static SPRITE_ANIM(12) s_SplashAnim0 = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 896, 0), getClut(128, 482)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 896, 0), getClut(128, 482)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 896, 0), getClut(128, 482)),
    },
};

static SPRITE_ANIM(8) s_SplashAnim1 = {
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

// not used
static SPRITE_ANIM(1) s_UnusedAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_CELL(16, SPRITE_TRANS, 10, 12, PAGE(1, 768, 0), getClut(128, 485)),
    },
};

static SPRITE_ANIM(1) s_FoamAnim0 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_CELL(32, SPRITE_TRANS, 4, 6, PAGE(1, 768, 0), getClut(128, 486)),
    },
};

// not used
static SPRITE_ANIM(1) s_UnusedAnim2 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_CELL(64, SPRITE_TRANS, 0, 3, PAGE(1, 768, 0), getClut(128, 483)),
    },
};

static SPRITE_ANIM(1) s_FoamAnim1 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_CELL(64, SPRITE_TRANS, 1, 3, PAGE(1, 768, 0), getClut(128, 484)),
    },
};

SpriteRenderDesc g_MagicSplash = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicSplashAnims[2] = {(SpriteAnim*)&s_SplashAnim0, (SpriteAnim*)&s_SplashAnim1};
SpriteRenderDesc g_MagicImpactExact = {(SpriteAnim*)&s_ImpactExactAnim, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicStream = {(SpriteAnim*)&s_StreamAnim, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicFoam = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicFoamAnims[2] = {(SpriteAnim*)&s_FoamAnim0, (SpriteAnim*)&s_FoamAnim1};
SpriteRenderDesc g_MagicDrop = {(SpriteAnim*)&s_FoamAnim1, {128, 128, 128, SPRITE_POLY}};
VECTOR g_MagicFountainScale = {0x5000, 0x5000, 0x5000};
ModelRenderDesc g_MagicFountain = {
    g_MizufukiFountainModel, MODEL_SEMI_TRANS | MODEL_NO_CULL, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
s16 g_MagicFountainLevel = 0;
SpriteRenderDesc g_MagicJet = {(SpriteAnim*)&s_JetAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
#endif
