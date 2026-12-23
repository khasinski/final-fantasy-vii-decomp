//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect jibaku2, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has jibaku2_data_jp.c
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

extern s32 g_Jibaku2ShockwaveModel[];

static SPRITE_ANIM(12) s_BurstAnim0 = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 832, 0), getClut(128, 483)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 832, 0), getClut(128, 483)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 832, 0), getClut(128, 483)),
    },
};

static SPRITE_ANIM(12) s_BurstAnim1 = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_FLIP_U | SPRITE_TRANS, 0, PAGE(1, 832, 0), getClut(128, 483)),
        SPRITE_ROW_64(SPRITE_FLIP_U | SPRITE_TRANS, 1, PAGE(1, 832, 0), getClut(128, 483)),
        SPRITE_ROW_64(SPRITE_FLIP_U | SPRITE_TRANS, 2, PAGE(1, 832, 0), getClut(128, 483)),
    },
};

static SPRITE_ANIM(12) s_BurstAnim2 = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_FLIP_V | SPRITE_TRANS, 0, PAGE(1, 832, 0), getClut(128, 483)),
        SPRITE_ROW_64(SPRITE_FLIP_V | SPRITE_TRANS, 1, PAGE(1, 832, 0), getClut(128, 483)),
        SPRITE_ROW_64(SPRITE_FLIP_V | SPRITE_TRANS, 2, PAGE(1, 832, 0), getClut(128, 483)),
    },
};

static SPRITE_ANIM(12) s_BurstAnim3 = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 0, PAGE(1, 832, 0), getClut(128, 483)),
        SPRITE_ROW_64(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 1, PAGE(1, 832, 0), getClut(128, 483)),
        SPRITE_ROW_64(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 2, PAGE(1, 832, 0), getClut(128, 483)),
    },
};

static SPRITE_ANIM(8) s_BurstAnim4 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 896, 0), getClut(128, 482)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 896, 0), getClut(128, 482)),
    },
};

static SPRITE_ANIM(16) s_BurstAnim5 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 768, 0), getClut(128, 480)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 768, 0), getClut(128, 480)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 768, 0), getClut(128, 480)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE(1, 768, 0), getClut(128, 480)),
    },
};

static SPRITE_ANIM(8) s_BurstAnim6 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_32(SPRITE_TRANS, 0, PAGE(1, 768, 256), getClut(112, 504)),
    },
};

static SPRITE_ANIM(20) s_DebrisAnim = {
    SPRITE_ANIM_MARK, 20, {
        SPRITE_CELL(32, 0, 0, 4, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(32, 0, 1, 4, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(32, 0, 2, 4, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(32, 0, 3, 4, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(16, 0, 0, 10, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(16, 0, 1, 10, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(16, 0, 2, 10, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(16, 0, 3, 10, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(16, 0, 4, 10, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(16, 0, 5, 10, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(16, 0, 6, 10, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(16, 0, 7, 10, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(16, 0, 0, 11, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(16, 0, 1, 11, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(16, 0, 2, 11, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(16, 0, 3, 11, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(16, 0, 4, 11, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(16, 0, 5, 11, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(16, 0, 6, 11, PAGE(1, 960, 0), getClut(128, 481)),
        SPRITE_CELL(16, 0, 7, 11, PAGE(1, 960, 0), getClut(128, 481)),
    },
};

static SPRITE_ANIM(8) s_RayAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 64, 128, PAGE(1, 896, 0), getClut(128, 484), 16, 16, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 80, 128, PAGE(1, 896, 0), getClut(128, 484), 16, 16, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 96, 128, PAGE(1, 896, 0), getClut(128, 484), 16, 16, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 112, 128, PAGE(1, 896, 0), getClut(128, 484), 16, 16, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 64, 160, PAGE(1, 896, 0), getClut(128, 484), 16, 16, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 80, 160, PAGE(1, 896, 0), getClut(128, 484), 16, 16, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 96, 160, PAGE(1, 896, 0), getClut(128, 484), 16, 16, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 112, 160, PAGE(1, 896, 0), getClut(128, 484), 16, 16, 32, 32),
    },
};

static SPRITE_ANIM(8) s_SmokeAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 960, 0), getClut(128, 485)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 960, 0), getClut(128, 485)),
    },
};

SpriteRenderDesc g_MagicBurst = {0, {128, 128, 128, SPRITE_POLY}};
// The code uses the first 6.
SpriteAnim* g_MagicBurstFrames[7] = {
    (SpriteAnim*)&s_BurstAnim0,
    (SpriteAnim*)&s_BurstAnim1,
    (SpriteAnim*)&s_BurstAnim2,
    (SpriteAnim*)&s_BurstAnim3,
    (SpriteAnim*)&s_BurstAnim4,
    (SpriteAnim*)&s_BurstAnim5,
    (SpriteAnim*)&s_BurstAnim6,
};
SpriteRenderDesc g_MagicSmoke = {(SpriteAnim*)&s_SmokeAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicDebris = {(SpriteAnim*)&s_DebrisAnim, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicSpike = {(SpriteAnim*)&s_RayAnim, {128, 128, 128, SPRITE_POLY}};
ModelRenderDesc g_MagicShockwave = {
    g_Jibaku2ShockwaveModel, MODEL_SEMI_TRANS | MODEL_NO_CULL, 0, 128, TPAGE(0, 1, 0, 0), 0,
};
#endif
