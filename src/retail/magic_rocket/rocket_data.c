//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect rocket.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has rocket_data_jp.c
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 481 + (row))

extern s32 g_RocketMissileModel[];
extern s32 g_RocketBlastModel[];
extern s32 g_RocketWaveModel[]; // g_MagicWaveModel of the code

static SPRITE_ANIM(3) s_FlameAnim = {
    SPRITE_ANIM_MARK, 3, {
        SPRITE_CELL(32, SPRITE_TRANS, 7, 0, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(32, SPRITE_TRANS, 7, 1, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(32, SPRITE_TRANS, 7, 2, PAGE(1, 896, 0), PALETTE(0)),
    },
};

static SPRITE_ANIM(16) s_PuffAnim0 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 960, 0), PALETTE(3)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 960, 0), PALETTE(3)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 960, 0), PALETTE(3)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE(1, 960, 0), PALETTE(3)),
    },
};

static SPRITE_ANIM(16) s_PuffAnim1 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_CELL(32, SPRITE_TRANS, 0, 0, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_CELL(32, SPRITE_TRANS, 1, 0, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_CELL(32, SPRITE_TRANS, 2, 0, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_CELL(32, SPRITE_TRANS, 3, 0, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_CELL(32, SPRITE_TRANS, 0, 1, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_CELL(32, SPRITE_TRANS, 1, 1, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_CELL(32, SPRITE_TRANS, 2, 1, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_CELL(32, SPRITE_TRANS, 3, 1, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_CELL(32, SPRITE_TRANS, 0, 2, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_CELL(32, SPRITE_TRANS, 1, 2, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_CELL(32, SPRITE_TRANS, 2, 2, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_CELL(32, SPRITE_TRANS, 3, 2, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_CELL(32, SPRITE_TRANS, 0, 3, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_CELL(32, SPRITE_TRANS, 1, 3, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_CELL(32, SPRITE_TRANS, 2, 3, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_CELL(32, SPRITE_TRANS, 3, 3, PAGE(1, 896, 0), PALETTE(5)),
    },
};

// g_MagicDustFrames is its number of frames.
static SPRITE_ANIM(8) s_PuffAnim2 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 896, 0), PALETTE(4)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE(1, 896, 0), PALETTE(4)),
    },
};

static SPRITE_ANIM(6) s_PuffAnim3 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_CELL(32, SPRITE_TRANS, 0, 7, PAGE(1, 832, 0), PALETTE(7)),
        SPRITE_CELL(32, SPRITE_TRANS, 1, 7, PAGE(1, 832, 0), PALETTE(7)),
        SPRITE_CELL(32, SPRITE_TRANS, 2, 7, PAGE(1, 832, 0), PALETTE(7)),
        SPRITE_CELL(32, SPRITE_TRANS, 3, 7, PAGE(1, 832, 0), PALETTE(7)),
        SPRITE_CELL(32, SPRITE_TRANS, 4, 7, PAGE(1, 832, 0), PALETTE(7)),
        SPRITE_CELL(32, SPRITE_TRANS, 5, 7, PAGE(1, 832, 0), PALETTE(7)),
    },
};

// not used
static SPRITE_ANIM(16) s_UnusedAnim = {
#include "../magic/anim_orb_16.h"
};

static SPRITE_ANIM(7) s_DebrisAnim = {
    SPRITE_ANIM_MARK, 7, {
#ifdef RETAIL_JP
        SPRITE_CELL(32, 0, 6, 0, PAGE(1, 896, 0), PALETTE(1)),
        SPRITE_CELL(32, 0, 6, 1, PAGE(1, 896, 0), PALETTE(1)),
        SPRITE_CELL(32, 0, 6, 2, PAGE(1, 896, 0), PALETTE(1)),
#else
        SPRITE_FRAME(0, -16, -16, 192, 0, PAGE(1, 896, 0), PALETTE(1), 32, 31, 32, 32),
        SPRITE_FRAME(0, -16, -16, 192, 32, PAGE(1, 896, 0), PALETTE(1), 32, 31, 32, 32),
        SPRITE_FRAME(0, -16, -16, 192, 64, PAGE(1, 896, 0), PALETTE(1), 32, 31, 32, 32),
#endif
        SPRITE_CELL(16, 0, 12, 6, PAGE(1, 896, 0), PALETTE(1)),
#ifdef RETAIL_JP
        SPRITE_CELL(16, 0, 13, 6, PAGE(1, 896, 0), PALETTE(1)),
        SPRITE_CELL(16, 0, 12, 7, PAGE(1, 896, 0), PALETTE(1)),
        SPRITE_CELL(16, 0, 13, 7, PAGE(1, 896, 0), PALETTE(1)),
#else
        SPRITE_FRAME(0, -8, -8, 208, 96, PAGE(1, 896, 0), PALETTE(1), 16, 15, 16, 16),
        SPRITE_FRAME(0, -8, -8, 192, 112, PAGE(1, 896, 0), PALETTE(1), 16, 16, 16, 15),
        SPRITE_FRAME(0, -8, -8, 208, 112, PAGE(1, 896, 0), PALETTE(1), 16, 15, 16, 15),
#endif
    },
};

SpriteRenderDesc g_MagicPuff = {0, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteAnim* g_MagicPuffAnims[4] = {
    (SpriteAnim*)&s_PuffAnim0,
    (SpriteAnim*)&s_PuffAnim1,
    (SpriteAnim*)&s_PuffAnim2,
    (SpriteAnim*)&s_PuffAnim3,
};
s16 g_MagicPuffSizes[4] = {0x1800, 0x2000, 0x2000, 0x3000};
SpriteRenderDesc g_MagicDust = {(SpriteAnim*)&s_PuffAnim2, {64, 64, 64, SPRITE_POLY_TRANS}};
VECTOR g_MagicMissileScale = {0x1000, 0x1000, 0x1000};
ModelRenderDesc g_MagicMissile = {g_RocketMissileModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
SVECTOR g_MagicMissileAngles = {-0x400, 0, 0};
SpriteRenderDesc g_MagicFlame = {(SpriteAnim*)&s_FlameAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicDebris = {(SpriteAnim*)&s_DebrisAnim, {128, 128, 128, SPRITE_POLY}};
SVECTOR g_MagicBlastRotation = {0, 0, 0};
ModelRenderDesc g_MagicBlast = {g_RocketBlastModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
s16 g_MagicWaveLevel = 8;
ModelRenderDesc g_MagicWave = {g_RocketWaveModel, 0, 0, 128, TPAGE(0, 1, 0, 0), 0};
#endif
