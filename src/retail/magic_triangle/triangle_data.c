//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect triangle.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has triangle_data_jp.c
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 482 + (row))

extern s32 g_TrianglePulseModel[];
extern s32 g_TriangleTriangleShadeModel[];
extern s32 g_TriangleTriangleModel[];
extern s32 g_TriangleTriangleModel2[];
extern s32 g_TriangleTriangleModel3[];
extern s32 g_TriangleTriangleModel4[];
extern s32 g_TriangleTriangleModel5[];
extern s32 g_TriangleTriangleModel6[];
extern s32 g_TriangleCornerModel[];
extern s32 g_TriangleRingModel[];
extern s32 g_TriangleRingModel2[];
extern s32 g_TriangleRingModel3[];
extern s32 g_TriangleRingModel4[];

static SPRITE_ANIM(12) s_SmokeAnim0 = {
#include "../magic/anim_sprite_12.h"
};

static SPRITE_ANIM(12) s_SmokeAnim1 = {
#include "../magic/anim_smoke_12.h"
};

static SPRITE_ANIM(12) s_SmokeAnim2 = {
#include "../magic/anim_smoke_12_2.h"
};

static SPRITE_ANIM(12) s_SmokeAnim3 = {
#include "../magic/anim_smoke_12_3.h"
};

static SPRITE_ANIM(8) s_SmokeAnim4 = {
#include "../magic/anim_sprite_8.h"
};

static SPRITE_ANIM(14) s_BoltAnim0 = {
    SPRITE_ANIM_MARK, 14, {
        SPRITE_FRAME(SPRITE_TRANS, -8, 0, 0, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 128, 128),
        SPRITE_FRAME(SPRITE_TRANS, -8, 0, 16, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, 0, 32, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, 0, 48, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, 0, 64, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, 0, 80, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, 0, 96, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, 0, 112, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, 0, 128, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, 0, 144, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, 0, 160, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, 0, 176, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, 0, 192, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, 0, 208, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
    },
};

static SPRITE_ANIM(14) s_BoltAnim1 = {
    SPRITE_ANIM_MARK, 14, {
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, 0, 0, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 128, 128),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, 0, 16, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, 0, 32, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, 0, 48, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, 0, 64, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, 0, 80, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, 0, 96, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, 0, 112, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, 0, 128, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, 0, 144, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, 0, 160, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, 0, 176, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, 0, 192, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, 0, 208, 0, PAGE(1, 896, 0), PALETTE(0), 16, 16, 248, 248),
    },
};

static SPRITE_ANIM(2) s_FlashAnim = {
    SPRITE_ANIM_MARK, 2, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 192, PAGE(1, 832, 0), PALETTE(2), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 192, PAGE(1, 832, 0), PALETTE(2), 64, 64, 64, 63),
    },
};

SpriteRenderDesc g_MagicSmoke = {0, {96, 96, 96, SPRITE_POLY}};
SpriteAnim* g_MagicSmokeAnims[5] = {
    (SpriteAnim*)&s_SmokeAnim0,
    (SpriteAnim*)&s_SmokeAnim1,
    (SpriteAnim*)&s_SmokeAnim2,
    (SpriteAnim*)&s_SmokeAnim3,
    (SpriteAnim*)&s_SmokeAnim4,
};
ModelRenderDesc g_MagicPulseModel = {
    g_TrianglePulseModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 128, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicPulseRotation = {-0x400, 0, 0};
s16 g_MagicTriangleLevel = 0;
ModelRenderDesc g_MagicTriangle = {0, MODEL_SEMI_TRANS | MODEL_NO_CULL, 0, 0, TPAGE(0, 1, 0, 0), 0};
ModelRenderDesc g_MagicTriangleShade = {
    g_TriangleTriangleShadeModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
s32* g_MagicTriangleModels[6] = {
    g_TriangleTriangleModel, g_TriangleTriangleModel2, g_TriangleTriangleModel3, g_TriangleTriangleModel4,
    g_TriangleTriangleModel5, g_TriangleTriangleModel6,
};
ModelRenderDesc g_MagicCorner = {g_TriangleCornerModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
SpriteRenderDesc g_MagicBolt = {0, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteAnim* g_MagicBoltAnims[2] = {(SpriteAnim*)&s_BoltAnim0, (SpriteAnim*)&s_BoltAnim1};
s16 g_MagicRingLevel = 0;
VECTOR g_MagicRingScale = {0x3000, 0x2000, 0x3000};
ModelRenderDesc g_MagicRing = {0, MODEL_SEMI_TRANS | MODEL_NO_CULL, 0, 0, TPAGE(0, 1, 0, 0), 0};
s32* g_MagicRingModels[4] = {g_TriangleRingModel, g_TriangleRingModel2, g_TriangleRingModel3, g_TriangleRingModel4};
SpriteRenderDesc g_MagicFlash = {(SpriteAnim*)&s_FlashAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
s16 g_MagicBoltDirections[12] = {2, 8, 5, 0, 3, 10, 1, 4, 6, 11, 7, 9};
#endif
