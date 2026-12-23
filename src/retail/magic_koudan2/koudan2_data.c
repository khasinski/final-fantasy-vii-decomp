//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect koudan2, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 480 + (row))

extern s32 g_Koudan2HitRingModel[];

#define SHOT_TEXELS(size, n) SPRITE_CELL_TEXELS(size, n)
#include "../magic/shot_anims.h"

static SPRITE_ANIM(7) s_PuffAnim = {
    SPRITE_ANIM_MARK, 7, {
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 0, 128, PAGE(1, 896, 0), PALETTE(17), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -24, -24, 0, 128, PAGE(1, 896, 0), PALETTE(18), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(2), -24, -24, 0, 128, PAGE(1, 896, 0), PALETTE(19), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(3), -24, -24, 0, 128, PAGE(1, 896, 0), PALETTE(20), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(4), -24, -24, 0, 128, PAGE(1, 896, 0), PALETTE(21), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(5), -24, -24, 0, 128, PAGE(1, 896, 0), PALETTE(22), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(6), -24, -24, 0, 128, PAGE(1, 896, 0), PALETTE(23), 48, 48, 48, 48),
    },
};

static SPRITE_ANIM(6) s_SparkAnim0 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 896, 0), PALETTE(14)),
#ifdef RETAIL_JP
        SPRITE_CELL(64, SPRITE_TRANS, 0, 1, PAGE(1, 896, 0), PALETTE(14)),
        SPRITE_CELL(64, SPRITE_TRANS, 1, 1, PAGE(1, 896, 0), PALETTE(14)),
#else
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 64, PAGE(1, 896, 0), PALETTE(14), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 64, PAGE(1, 896, 0), PALETTE(14), 64, 64, 64, 63),
#endif
    },
};

static SPRITE_ANIM(6) s_SparkAnim1 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_ROW_64(SPRITE_TRANS | SPRITE_PALETTE(1), 0, PAGE(1, 896, 0), PALETTE(15)),
#ifdef RETAIL_JP
        SPRITE_CELL(64, SPRITE_TRANS | SPRITE_PALETTE(1), 0, 1, PAGE(1, 896, 0), PALETTE(15)),
        SPRITE_CELL(64, SPRITE_TRANS | SPRITE_PALETTE(1), 1, 1, PAGE(1, 896, 0), PALETTE(15)),
#else
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -32, -32, 0, 64, PAGE(1, 896, 0), PALETTE(15), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -32, -32, 64, 64, PAGE(1, 896, 0), PALETTE(15), 64, 64, 64, 63),
#endif
    },
};

static SPRITE_ANIM(6) s_SparkAnim2 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_ROW_64(SPRITE_TRANS | SPRITE_PALETTE(2), 0, PAGE(1, 896, 0), PALETTE(16)),
#ifdef RETAIL_JP
        SPRITE_CELL(64, SPRITE_TRANS | SPRITE_PALETTE(2), 0, 1, PAGE(1, 896, 0), PALETTE(16)),
        SPRITE_CELL(64, SPRITE_TRANS | SPRITE_PALETTE(2), 1, 1, PAGE(1, 896, 0), PALETTE(16)),
#else
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(2), -32, -32, 0, 64, PAGE(1, 896, 0), PALETTE(16), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(2), -32, -32, 64, 64, PAGE(1, 896, 0), PALETTE(16), 64, 64, 64, 63),
#endif
    },
};

SpriteRenderDesc g_MagicPuff = {(SpriteAnim*)&s_PuffAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicSpark = {0, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteAnim* g_MagicSparkAnimations[3] = {
    (SpriteAnim*)&s_SparkAnim0,
    (SpriteAnim*)&s_SparkAnim1,
    (SpriteAnim*)&s_SparkAnim2,
};
SpriteRenderDesc g_MagicShot = {0, {128, 128, 128, SPRITE_POLY}};
ModelRenderDesc g_MagicHitRing = {
    g_Koudan2HitRingModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 128, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicHitRingRotation = {-0x400, 0, 0};
