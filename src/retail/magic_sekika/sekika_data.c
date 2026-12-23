//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect sekika.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has sekika_data_jp.c
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

extern s32 g_SekikaPulseModel[];
extern s32 g_SekikaStatueModel[];
extern s32 g_SekikaStatueModel2[];
extern s32 g_SekikaStatueModel3[];
extern s32 g_SekikaStatueModel4[];
extern s32 g_SekikaStatueModel5[];
extern s32 g_SekikaStatueModel6[];
extern s32 g_SekikaStatueModel7[];
extern s32 g_SekikaStatueModel8[];

// not used
static SPRITE_ANIM(8) s_UnusedAnim = {
#include "../magic/anim_sprite_8_2.h"
};

// not used
static SPRITE_ANIM(12) s_UnusedAnim2 = {
#include "../magic/anim_sprite_12.h"
};

static SPRITE_ANIM(6) s_PuffAnim0 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 0, PAGE(1, 896, 0), getClut(128, 483), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 0, PAGE(1, 896, 0), getClut(128, 483), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 0, PAGE(1, 896, 0), getClut(128, 483), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 0, PAGE(1, 896, 0), getClut(128, 483), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 64, PAGE(1, 896, 0), getClut(128, 483), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 64, PAGE(1, 896, 0), getClut(128, 483), 64, 64, 64, 64),
    },
};

static SPRITE_ANIM(6) s_PuffAnim1 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -32, -32, 0, 0, PAGE(1, 896, 0), getClut(128, 484), 64, 64, 64,
            64),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -32, -32, 64, 0, PAGE(1, 896, 0), getClut(128, 484), 64, 64, 64,
            64),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -32, -32, 128, 0, PAGE(1, 896, 0), getClut(128, 484), 64, 64, 64,
            64),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -32, -32, 192, 0, PAGE(1, 896, 0), getClut(128, 484), 64, 63, 64,
            64),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -32, -32, 0, 64, PAGE(1, 896, 0), getClut(128, 484), 64, 64, 64,
            64),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -32, -32, 64, 64, PAGE(1, 896, 0), getClut(128, 484), 64, 64, 64,
            64),
    },
};

static SPRITE_ANIM(6) s_PuffAnim2 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(2), -32, -32, 0, 0, PAGE(1, 896, 0), getClut(128, 485), 64, 64, 64,
            64),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(2), -32, -32, 64, 0, PAGE(1, 896, 0), getClut(128, 485), 64, 64, 64,
            64),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(2), -32, -32, 128, 0, PAGE(1, 896, 0), getClut(128, 485), 64, 64, 64,
            64),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(2), -32, -32, 192, 0, PAGE(1, 896, 0), getClut(128, 485), 64, 63, 64,
            64),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(2), -32, -32, 0, 64, PAGE(1, 896, 0), getClut(128, 485), 64, 64, 64,
            64),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(2), -32, -32, 64, 64, PAGE(1, 896, 0), getClut(128, 485), 64, 64, 64,
            64),
    },
};

// g_MagicSparkFrames is its number of frames.
static SPRITE_ANIM(8) s_SparkAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(6), -16, -16, 0, 64, PAGE(1, 640, 256), getClut(112, 486), 32, 32,
            32, 32),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(6), -16, -16, 32, 64, PAGE(1, 640, 256), getClut(112, 486), 32, 32,
            32, 32),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(6), -16, -16, 64, 64, PAGE(1, 640, 256), getClut(112, 486), 32, 32,
            32, 32),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(6), -16, -16, 96, 64, PAGE(1, 640, 256), getClut(112, 486), 32, 32,
            32, 32),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(6), -16, -16, 128, 64, PAGE(1, 640, 256), getClut(112, 486), 32, 32,
            32, 32),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(6), -16, -16, 160, 64, PAGE(1, 640, 256), getClut(112, 486), 32, 32,
            32, 32),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(6), -16, -16, 192, 64, PAGE(1, 640, 256), getClut(112, 486), 32, 32,
            32, 32),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(6), -16, -16, 224, 64, PAGE(1, 640, 256), getClut(112, 486), 32, 31,
            32, 32),
    },
};

SpriteRenderDesc g_MagicBeamImpact = {0, {96, 96, 96, SPRITE_POLY}};
SpriteRenderDesc g_MagicPuff = {0, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteAnim* g_MagicPuffAnims[3] = {(SpriteAnim*)&s_PuffAnim0, (SpriteAnim*)&s_PuffAnim1, (SpriteAnim*)&s_PuffAnim2};
SpriteRenderDesc g_MagicSpark = {(SpriteAnim*)&s_SparkAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicDust = {(SpriteAnim*)&s_SparkAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
ModelRenderDesc g_MagicPulseModel = {
    g_SekikaPulseModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 128, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicPulseRotation = {-0x400, 0, 0};
SVECTOR g_MagicStatueAngles = {0, 0, 0};
VECTOR g_MagicStatueScale = {0x2800, 0x2800, 0x2800};
ModelRenderDesc g_MagicStatue = {0, MODEL_NO_CULL, 0, 128, TPAGE(0, 1, 0, 0), 0};
s32* g_MagicStatueModels[8] = {
    g_SekikaStatueModel, g_SekikaStatueModel2, g_SekikaStatueModel3, g_SekikaStatueModel4, g_SekikaStatueModel5,
    g_SekikaStatueModel6, g_SekikaStatueModel7, g_SekikaStatueModel8,
};
s16 g_MagicBeamLevel = 0;
ModelRenderDesc g_MagicBeam = {0, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
#endif
