//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect yami.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

extern s32 g_YamiMissileModel[];
extern s32 g_YamiMissileModel2[];
extern s32 g_YamiMissileModel3[];
extern s32 g_YamiMissileModel4[];
extern s32 g_YamiMissileModel5[];
extern s32 g_YamiMissileModel6[];
extern s32 g_YamiMissileModel7[];
extern s32 g_YamiMissileModel8[];
extern s32 g_YamiMissileModel9[];
extern s32 g_YamiMissileModel10[];

// g_MagicFlameFrameCount is its number of frames.
static SPRITE_ANIM(3) s_FlameAnim = {
#include "../magic/anim_flame_3.h"
};

static SPRITE_ANIM(6) s_ExhaustAnim = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 128, PAGE(1, 768, 0), getClut(128, 482), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 128, PAGE(1, 768, 0), getClut(128, 482), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 128, PAGE(1, 768, 0), getClut(128, 482), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 128, PAGE(1, 768, 0), getClut(128, 482), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 128, PAGE(1, 768, 0), getClut(128, 482), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 128, PAGE(1, 768, 0), getClut(128, 482), 32, 32, 32, 32),
    },
};

// g_MagicPuffFrameCount is its number of frames.
static SPRITE_ANIM(16) s_PuffAnim = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 0, PAGE(2, 960, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 0, PAGE(2, 960, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 0, PAGE(2, 960, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 0, PAGE(2, 960, 0), getClut(128, 481), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 64, PAGE(2, 960, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 64, PAGE(2, 960, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 64, PAGE(2, 960, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 64, PAGE(2, 960, 0), getClut(128, 481), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 128, PAGE(2, 960, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 128, PAGE(2, 960, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 128, PAGE(2, 960, 0), getClut(128, 481), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 128, PAGE(2, 960, 0), getClut(128, 481), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 192, PAGE(2, 960, 0), getClut(128, 481), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 192, PAGE(2, 960, 0), getClut(128, 481), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 192, PAGE(2, 960, 0), getClut(128, 481), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 192, PAGE(2, 960, 0), getClut(128, 481), 64, 63, 64, 63),
    },
};

// g_MagicImpactExactFrameCount is its number of frames.
static SPRITE_ANIM(8) s_ImpactExactAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS | SPRITE_PALETTE(3), -16, -16, 0, 128, PAGE(1, 640, 256), getClut(112,
            483), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS | SPRITE_PALETTE(3), -16, -16, 32, 128, PAGE(1, 640, 256),
            getClut(112, 483), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS | SPRITE_PALETTE(3), -16, -16, 64, 128, PAGE(1, 640, 256),
            getClut(112, 483), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS | SPRITE_PALETTE(3), -16, -16, 96, 128, PAGE(1, 640, 256),
            getClut(112, 483), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS | SPRITE_PALETTE(3), -16, -16, 128, 128, PAGE(1, 640, 256),
            getClut(112, 483), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS | SPRITE_PALETTE(3), -16, -16, 160, 128, PAGE(1, 640, 256),
            getClut(112, 483), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS | SPRITE_PALETTE(3), -16, -16, 192, 128, PAGE(1, 640, 256),
            getClut(112, 483), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS | SPRITE_PALETTE(3), -16, -16, 224, 128, PAGE(1, 640, 256),
            getClut(112, 483), 32, 31, 32, 32),
    },
};

SpriteRenderDesc g_MagicImpactExact = {(SpriteAnim*)&s_ImpactExactAnim, {96, 96, 96, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicPuff = {(SpriteAnim*)&s_PuffAnim, {16, 16, 16, SPRITE_POLY_TRANS}};
VECTOR g_MagicMissileScale = {0xC00, 0xC00, 0xC00};
ModelRenderDesc g_MagicMissile = {0, MODEL_DEPTH_CUE, 0, 128, TPAGE(0, 1, 0, 0), 0};
SpriteRenderDesc g_MagicFlame = {(SpriteAnim*)&s_FlameAnim, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicExhaust = {(SpriteAnim*)&s_ExhaustAnim, {128, 128, 128, SPRITE_POLY}};
s32* g_MagicMissileModels[10] = {
    g_YamiMissileModel, g_YamiMissileModel2, g_YamiMissileModel3, g_YamiMissileModel4, g_YamiMissileModel5, g_YamiMissileModel6,
    g_YamiMissileModel7, g_YamiMissileModel8, g_YamiMissileModel9, g_YamiMissileModel10,
};
